#include "Plot/FarmPlotActor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#include "Plot/FarmField.h"
#include "Crop/CropDataAsset.h"
#include "Items/ItemDataAsset.h"
#include "Items/ToolItemDataAsset.h"
#include "Time/TimeSubsystem.h"
#include "Tools/EToolType.h"
#include "Tools/ToolHolder.h"

DEFINE_LOG_CATEGORY_STATIC(LogFarmPlot, Log, All);

AFarmPlotActor::AFarmPlotActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// --- 土地组件 ---
	PlotMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlotMesh"));
	PlotMesh->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(
		TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		PlotMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	PlotMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 0.1f));  // 压成薄方块

	PlotMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PlotMesh->SetCollisionObjectType(ECC_GameTraceChannel1);
	PlotMesh->SetCollisionResponseToAllChannels(ECR_Block);
	PlotMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap);
	PlotMesh->SetGenerateOverlapEvents(true);

	// --- 作物组件 ---
	CropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CropMesh"));
	CropMesh->SetupAttachment(SceneRoot);  // 关键:挂 SceneRoot,不挂 PlotMesh
	CropMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 10.0f));  // 大致在 PlotMesh 顶面上方
	CropMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CropMesh->SetGenerateOverlapEvents(false);
	CropMesh->SetVisibility(false);
}

void AFarmPlotActor::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTimeSubsystem* TimeSS = GI->GetSubsystem<UTimeSubsystem>())
		{
			TimeSS->OnNewDay.AddDynamic(this, &AFarmPlotActor::HandleNewDay);
		}
	}

	if (const AFarmField* Field = Cast<AFarmField>(GetOwner()); Field && Field->Furrows)
	{
		// Grid cells are addressed by row/column. They must not compete with overlap targets.
		PlotMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PlotMesh->SetStaticMesh(Field->Furrows);
		PlotMesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 1.f));
		PlotMesh->SetMaterial(0, Field->Furrows->GetMaterial(0));
		CropMesh->SetRelativeLocation(FVector(0, 0, 7));
	}
	if (PlotMesh)
	{
		DynamicMaterial = PlotMesh->CreateAndSetMaterialInstanceDynamic(0);
	}
	UpdateVisual();
}

void AFarmPlotActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTimeSubsystem* TimeSS = GI->GetSubsystem<UTimeSubsystem>())
		{
			TimeSS->OnNewDay.RemoveDynamic(this, &AFarmPlotActor::HandleNewDay);
		}
	}

	Super::EndPlay(EndPlayReason);
}

FText AFarmPlotActor::GetInteractText_Implementation() const
{
	switch (State)
	{
	case EPlotState::Raw:    return FText::FromString(TEXT("Plot (Raw)"));
	case EPlotState::Tilled: return FText::FromString(TEXT("Plot (Tilled)"));
	case EPlotState::Seeded: return FText::FromString(TEXT("Plot (Seeded)"));
	case EPlotState::Mature: return FText::FromString(TEXT("Plot (Mature) - Harvest"));
	default:                 return FText::FromString(TEXT("Plot"));
	}
}

EPlotAction AFarmPlotActor::ActionFor(EPlotState Soil, bool bWet, const UItemDataAsset* Item)
{
	const UToolItemDataAsset* Tool = Cast<UToolItemDataAsset>(Item);
	if (Soil == EPlotState::Raw && Tool && Tool->ToolType == EToolType::Hoe)
		return EPlotAction::Till;
	if (Soil == EPlotState::Tilled && Cast<UCropDataAsset>(Item))
		return EPlotAction::Sow;
	if (Soil == EPlotState::Seeded && !bWet && Tool && Tool->ToolType == EToolType::WateringCan)
		return EPlotAction::Water;
	if (Soil == EPlotState::Mature)
		return EPlotAction::Harvest;
	return EPlotAction::None;
}

bool AFarmPlotActor::CanInteract_Implementation(AActor* Interactor) const
{
	return IsValid(Interactor) && Interactor->Implements<UToolHolder>() &&
		ActionFor(State, bWatered, IToolHolder::Execute_GetCurrentItem(Interactor)) != EPlotAction::None;
}

void AFarmPlotActor::Interact_Implementation(AActor* Interactor)
{
	if (IsValid(Interactor) && Interactor->Implements<UToolHolder>())
	{
		TryWork(Interactor, ActionFor(State, bWatered, IToolHolder::Execute_GetCurrentItem(Interactor)));
	}
}

bool AFarmPlotActor::TryWork(AActor* Interactor, EPlotAction Expected)
{
	if (!IsValid(Interactor) || !Interactor->Implements<UToolHolder>()) return false;
	UItemDataAsset* Item = IToolHolder::Execute_GetCurrentItem(Interactor);
	if (ActionFor(State, bWatered, Item) != Expected) return false;

	switch (Expected)
	{
	case EPlotAction::Till:
		State = EPlotState::Tilled;
		break;
	case EPlotAction::Sow:
		if (!IToolHolder::Execute_ConsumeCurrentItem(Interactor, 1)) return false;
		Crop = CastChecked<UCropDataAsset>(Item);
		GrowthProgress = 0;
		bWatered = false;
		State = EPlotState::Seeded;
		break;
	case EPlotAction::Water:
		bWatered = true;
		break;
	case EPlotAction::Harvest:
		if (!Crop || !Crop->ProduceItem ||
			IToolHolder::Execute_AwardItem(Interactor, Crop->ProduceItem, 1) != 1) return false;
		State = EPlotState::Raw;
		Crop = nullptr;
		GrowthProgress = 0;
		bWatered = false;
		break;
	default:
		return false;
	}
	UpdateVisual();
	return true;
}

void AFarmPlotActor::HandleNewDay(int32 NewDayNumber)
{
	if (State == EPlotState::Seeded && bWatered && Crop)
	{
		++GrowthProgress;
		if (GrowthProgress >= Crop->GrowthDaysRequired)
		{
			State = EPlotState::Mature;
		}
	}

	bWatered = false;

	UpdateVisual();
}

void AFarmPlotActor::UpdateVisual()
{
	UpdateSoilVisual();
	UpdateCropVisual();
}

void AFarmPlotActor::UpdateSoilVisual()
{
	if (!DynamicMaterial)
	{
		return;
	}

	FLinearColor Color;
	if (GetOwner() && GetOwner()->IsA<AFarmField>())
	{
		Color = bWatered ? FLinearColor(.081f,.036f,.026f) : FLinearColor(.32f,.145f,.074f);
	}
	else if (State == EPlotState::Raw)
	{
		Color = FLinearColor(0.60f, 0.40f, 0.20f);  // 浅棕(未开垦)
	}
	else
	{
		// Tilled / Seeded / Mature 共用土壤色,只看 bWatered
		Color = bWatered
			? FLinearColor(0.112f, 0.049f, 0.028f)     // 深棕(已浇水)
			: FLinearColor(0.56f, 0.266f, 0.118f);    // 中棕(未浇水)
	}

	DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
}

void AFarmPlotActor::UpdateCropVisual()
{
	if (!CropMesh)
	{
		return;
	}

	const bool bShouldShow =
		Crop && Crop->GrowthStageMeshes.Num() > 0
		&& (State == EPlotState::Seeded || State == EPlotState::Mature);

	if (!bShouldShow)
	{
		CropMesh->SetVisibility(false);
		CropMesh->SetStaticMesh(nullptr);
		return;
	}

	const int32 Num = Crop->GrowthStageMeshes.Num();
	int32 Stage = 0;
	if (State == EPlotState::Mature)
	{
		Stage = Num - 1;
	}
	else  // Seeded
	{
		const int32 Days = FMath::Max(1, Crop->GrowthDaysRequired);
		Stage = FMath::Clamp((GrowthProgress * Num) / Days, 0, Num - 1);
	}

	CropMesh->SetStaticMesh(Crop->GrowthStageMeshes[Stage]);
	CropMesh->SetVisibility(true);
}
