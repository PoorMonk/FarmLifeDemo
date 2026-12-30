#include "Plot/FarmActionComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifyToolHit.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Crop/CropDataAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "FarmLifeDemo/FarmLifeDemoCharacter.h"
#include "Interaction/InteractionComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Items/ItemDataAsset.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Plot/FarmField.h"
#include "UI/FarmHintWidget.h"
#include "UObject/ConstructorHelpers.h"

bool FFarmFocus::SameCell(const FFarmFocus& Other) const
{
	if (Field.IsValid()) return Field == Other.Field && Cell == Other.Cell;
	return Plot.IsValid() && Plot == Other.Plot;
}

UFarmActionComponent::UFarmActionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = .033f;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Frame(TEXT("/Game/Farm/Field/SM_Brackets"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Drop(TEXT("/Game/Farm/Field/SM_Drop"));
	CursorMesh = Frame.Object;
	DropMesh = Drop.Object;
}

void UFarmActionComponent::BeginPlay()
{
	Super::BeginPlay();
	Farmer = CastChecked<AFarmLifeDemoCharacter>(GetOwner());
	for (TActorIterator<AFarmField> It(GetWorld()); It; ++It) Fields.Add(*It);

	Cursor = NewObject<UStaticMeshComponent>(Farmer);
	Particles = NewObject<UInstancedStaticMeshComponent>(Farmer);
	CropVisual = NewObject<UStaticMeshComponent>(Farmer, TEXT("CropVisual"));
	CropVisual->SetVisibility(false);
	Cursor->SetStaticMesh(CursorMesh);
	Particles->SetStaticMesh(DropMesh);
	for (UStaticMeshComponent* Visual : {Cursor.Get(), CropVisual.Get(), static_cast<UStaticMeshComponent*>(Particles.Get())})
	{
		Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Visual->SetCastShadow(false);
		Visual->SetCanEverAffectNavigation(false);
		Visual->RegisterComponent();
	}
	CursorColor = Cursor->CreateDynamicMaterialInstance(0);
	Cursor->SetVisibility(false);
	Particles->CreateDynamicMaterialInstance(0);
}

void UFarmActionComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	Cancel();
	if (Hint) Hint->RemoveFromParent();
	if (Cursor) Cursor->DestroyComponent();
	if (Particles) Particles->DestroyComponent();
	if (CropVisual) CropVisual->DestroyComponent();
	Super::EndPlay(Reason);
}

FFarmFocus UFarmActionComponent::Resolve() const
{
	FFarmFocus Focus;
	if (!Farmer || !Farmer->InteractionComponent->bInteractionEnabled) return Focus;
	const FVector Origin = Farmer->GetActorLocation();
	const FVector Aim = Origin + Farmer->GetActorForwardVector() * AFarmField::Spacing;
	UItemDataAsset* Item = Farmer->Inventory->GetSelectedItem();

	for (const auto& Weak : Fields)
	{
		AFarmField* Field = Weak.Get();
		if (!Field || FMath::Abs(Field->GetActorLocation().Z - Origin.Z) > 175) continue;
		const FIntPoint Cell = Field->CellAt(Aim);
		if (!AFarmField::Contains(Cell))
		{
			if (AFarmField::Contains(Field->CellAt(Origin)) &&
				AFarmPlotActor::ActionFor(EPlotState::Raw, false, Item) == EPlotAction::Till)
			{
				Focus.Center = Field->Center(Cell);
				Focus.bBlocked = true;
			}
			continue;
		}
		Focus.Field = Field;
		Focus.Cell = Cell;
		Focus.Center = Field->Center(Cell);
		Focus.Plot = Field->FindPlot(Cell);
		Focus.bBlocked = !Focus.Plot.IsValid() && !Field->CanTill(Cell, Farmer);
		break;
	}

	if (!Focus.Field.IsValid())
	{
		AActor* Candidate = Farmer->InteractionComponent->CurrentInteractableActor;
		if (!IsValid(Candidate)) return Focus;
		AFarmPlotActor* Plot = Cast<AFarmPlotActor>(Candidate);
		if (!Plot) return {};
		Focus.Plot = Plot;
		Focus.Center = Plot->GetActorLocation();
		Focus.bBlocked = FVector::Dist2D(Origin, Focus.Center) > Farmer->InteractionComponent->DetectionRadius ||
			FMath::Abs(Origin.Z - Focus.Center.Z) > 175;
	}

	if (!Focus.bBlocked)
	{
		const AFarmPlotActor* Plot = Focus.Plot.Get();
		Focus.Action = AFarmPlotActor::ActionFor(Plot ? Plot->State : EPlotState::Raw, Plot && Plot->bWatered, Item);
	}
	return Focus;
}

bool UFarmActionComponent::Press()
{
	if (IsWorking()) return true;
	const FFarmFocus Focus = Resolve();
	if (!Focus.IsFarm()) return Focus.bBlocked;
	bHeld = Focus.Field.IsValid() && Focus.Action != EPlotAction::Harvest;
	LastWorked = {};
	FullHintUntil = 0;
	Start(Focus);
	return true;
}

void UFarmActionComponent::Start(const FFarmFocus& Focus)
{
	if (Focus.Action == EPlotAction::None || IsWorking()) return;
	// Montage_Play may synchronously interrupt the previous swing's recovery.
	WorkingInstanceID = INDEX_NONE;
	WorkingMontage.Reset();
	ResetCropVisual();
	Pending = Focus;
	LockedSlot = Farmer->Inventory->SelectedSlotIndex;
	LockedItem = Farmer->Inventory->GetSelectedItem();

	const AFarmPlotActor* Plot = Focus.Plot.Get();
	UAnimMontage* Clip = Focus.Action == EPlotAction::Harvest
		? (Plot && Plot->Crop ? Plot->Crop->HarvestMontage.Get() : nullptr)
		: Farmer->GetToolUseMontage();
	if (Clip)
	{
		UAnimInstance* Anim = Farmer->GetMesh()->GetAnimInstance();
		FAnimMontageInstance* Instance = Anim && Anim->Montage_Play(Clip) > 0.f
			? Anim->GetActiveInstanceForMontage(Clip) : nullptr;
		if (!Instance)
		{
			UE_LOG(LogFarmLifeDemoCharacter, Warning, TEXT("Cannot play %s"), *GetNameSafe(Clip));
			Cancel();
			return;
		}
		WorkingMontage = Clip;
		WorkingInstanceID = Instance->GetInstanceID();
		WorkingAction = Focus.Action;
		if (IsHarvesting()) Farmer->UpdateToolMesh();
		if (Focus.Action == EPlotAction::Sow)
		{
			const FAnimNotifyEvent* HitEvent = Clip->Notifies.FindByPredicate([](const FAnimNotifyEvent& Event)
			{
				return Event.Notify && Event.Notify->IsA<UAnimNotifyToolHit>();
			});
			SowHitTime = HitEvent ? HitEvent->GetTriggerTime() : 0.f;
		}
		Instance->OnMontageBlendingOutStarted.BindWeakLambda(this,
			[this, ID = WorkingInstanceID](UAnimMontage* Montage, bool bInterrupted)
			{
				if (bInterrupted) MontageEnded(Montage, true, ID);
			});
		Instance->OnMontageEnded.BindUObject(this, &UFarmActionComponent::MontageEnded, WorkingInstanceID);
		return;
	}
	Hit();
}

void UFarmActionComponent::MontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 InstanceID)
{
	// A new swing can reuse the same montage while the old instance is blending out.
	if (InstanceID != WorkingInstanceID || Montage != WorkingMontage.Get()) return;
	if (bInterrupted || IsWorking())
	{
		bHeld = false;
		LastWorked = {};
	}
	if (IsWorking() && !bInterrupted)
		UE_LOG(LogFarmLifeDemoCharacter, Warning, TEXT("No ToolHit in %s"), *GetNameSafe(Montage));
	WorkingMontage.Reset();
	WorkingInstanceID = INDEX_NONE;
	Pending = {};
	ResetCropVisual();
}

void UFarmActionComponent::Release()
{
	// A tap commits its first swing. Stop a queued follow-up before it can land.
	if (LastWorked.IsFarm() && IsWorking())
	{
		Cancel();
		return;
	}
	bHeld = false;
	LastWorked = {};
}

void UFarmActionComponent::Cancel()
{
	bHeld = false;
	LastWorked = {};
	Pending = {};
	WorkingInstanceID = INDEX_NONE;
	if (UAnimMontage* Clip = WorkingMontage.Get())
	{
		WorkingMontage.Reset();
		if (UAnimInstance* Anim = Farmer->GetMesh()->GetAnimInstance())
			Anim->Montage_Stop(.12f, Clip);
	}
	ResetCropVisual();
}

void UFarmActionComponent::Hit(int32 NotifyInstanceID)
{
	if (!IsWorking()) return;
	// A long frame can cross both ToolHit and natural blend-out. The notify still
	// identifies the swing, even though UE no longer lists it as active.
	if (NotifyInstanceID == INDEX_NONE && WorkingMontage.IsValid())
	{
		UAnimInstance* Anim = Farmer->GetMesh()->GetAnimInstance();
		const auto* Active = Anim ? Anim->GetActiveInstanceForMontage(WorkingMontage.Get()) : nullptr;
		if (!Active) return;
		NotifyInstanceID = Active->GetInstanceID();
	}
	if (NotifyInstanceID != WorkingInstanceID) return;
	const FFarmFocus Target = Pending;
	Pending = {}; // Consume before mutating inventory, even for a repeated notify.
	if (Target.Action == EPlotAction::Sow) CropVisual->SetVisibility(false);
	const auto* Inventory = Farmer->Inventory.Get();
	if (!Farmer->InteractionComponent->bInteractionEnabled || LockedSlot != Inventory->SelectedSlotIndex ||
		LockedItem.Get() != Inventory->GetSelectedItem()) return;
	if (FVector::Dist2D(Farmer->GetActorLocation(),Target.Center) > Farmer->InteractionComponent->DetectionRadius ||
		FMath::Abs(Farmer->GetActorLocation().Z-Target.Center.Z) > 175) return;
	AFarmField* Field = Target.Field.Get();
	AFarmPlotActor* Plot = Target.Plot.Get();
	if (Target.Field.IsStale() || Target.Plot.IsStale() || (Field && Field->FindPlot(Target.Cell) != Plot)) return;

	// TryWork clears the mature mesh and a field may immediately destroy its plot.
	UStaticMesh* Produce = IsHarvesting() && Plot ? Plot->CropMesh->GetStaticMesh() : nullptr;
	const bool bDone = Plot ? Plot->TryWork(Farmer, Target.Action) :
		Field && Target.Action == EPlotAction::Till && Field->Till(Target.Cell, Farmer);
	if (!bDone)
	{
		if (Target.Action == EPlotAction::Harvest) FullHintUntil = GetWorld()->GetTimeSeconds() + 1.6;
		return;
	}
	if (Produce)
	{
		CropVisualStart = Plot->CropMesh->GetComponentLocation();
		CropVisual->SetStaticMesh(Produce);
		CropVisual->SetWorldTransform(Plot->CropMesh->GetComponentTransform());
		CropVisual->SetVisibility(true);
		LiftAge = 0.f;
	}
	if (Field && Target.Action == EPlotAction::Harvest) Field->ClearHarvested(Target.Cell);
	if (bHeld) LastWorked = Target;
	NextActionTime = GetWorld()->GetTimeSeconds() + .18;
	if (Target.Action == EPlotAction::Till || Target.Action == EPlotAction::Water)
		Burst(Target.Action, Target.Center);
}

void UFarmActionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(DeltaTime, TickType, Tick);
	UpdateBurst(DeltaTime);
	UpdateCropVisual(DeltaTime);
	if (!Farmer->IsLocallyControlled() || !Farmer->InteractionComponent->bInteractionEnabled)
	{
		if (IsWorking() || bHeld) Cancel();
		Cursor->SetVisibility(false);
		if (Hint) Hint->ShowHint({}, FLinearColor::White);
		return;
	}
	if (!Hint)
	{
		Hint = CreateWidget<UFarmHintWidget>(Cast<APlayerController>(Farmer->GetController()), UFarmHintWidget::StaticClass());
		if (Hint) Hint->AddToViewport(2);
	}
	const FFarmFocus Focus = IsWorking() ? Pending : Resolve();
	if (bHeld && !Focus.Field.IsValid()) Release();
	Preview(Focus);
	if (bHeld && !IsWorking() && !WorkingMontage.IsValid() && Focus.Field.IsValid() &&
		!Focus.SameCell(LastWorked) && Focus.Action != EPlotAction::Harvest && GetWorld()->GetTimeSeconds() >= NextActionTime)
	{
		Start(Focus);
	}
}

void UFarmActionComponent::ResetCropVisual()
{
	const bool bRestoreTool = IsHarvesting();
	WorkingAction = EPlotAction::None;
	if (CropVisual && CropVisual->GetStaticMesh())
	{
		CropVisual->SetVisibility(false);
		CropVisual->EmptyOverrideMaterials();
		CropVisual->SetStaticMesh(nullptr);
	}
	if (bRestoreTool) Farmer->UpdateToolMesh();
}

void UFarmActionComponent::UpdateCropVisual(float DeltaTime)
{
	if (Pending.Action == EPlotAction::Sow && SowHitTime > 0.f && WorkingMontage.IsValid())
	{
		const UAnimInstance* Anim = Farmer->GetMesh()->GetAnimInstance();
		if (!Anim || Anim->GetCurrentActiveMontage() != WorkingMontage.Get())
		{
			CropVisual->SetVisibility(false);
			return;
		}
		// Release halfway through the wind-up. Follow montage time so rate changes
		// cannot separate the seed landing from the inventory debit at ToolHit.
		const float T = 2.f * Anim->Montage_GetPosition(WorkingMontage.Get()) / SowHitTime - 1.f;
		if (T < 0.f || T > 1.f) return;
		if (!CropVisual->IsVisible())
		{
			CropVisualStart = Farmer->GetMesh()->GetSocketLocation(TEXT("middle_02_r"));
			CropVisual->SetStaticMesh(DropMesh);
			CropVisual->SetVectorParameterValueOnMaterials(TEXT("BaseColor"), FVector(1.4,.58,.08));
			CropVisual->SetVisibility(true);
		}
		const FVector End = Pending.Center + FVector(0,0,8);
		const FVector Position = FMath::Lerp(CropVisualStart, End, T) + FVector(0,0,55*T*(1-T));
		CropVisual->SetWorldTransform(FTransform(FRotator(T*270,0,0), Position, FVector(3.1,3.1,4.6)));
	}
	else if (IsHarvesting() && CropVisual->IsVisible())
	{
		LiftAge += DeltaTime;
		const float Reach = FMath::SmoothStep(0.f, .13f, LiftAge);
		const float Scale = 1.f - FMath::SmoothStep(.30f, .50f, LiftAge);
		const FVector Palm = Farmer->GetMesh()->GetSocketLocation(Farmer->ToolMesh->GetAttachSocketName());
		const float GripHeight = CropVisual->GetStaticMesh()->GetBounds().BoxExtent.Z * .7f;
		const FVector Root = Palm - FVector(0,0,GripHeight * Scale);
		CropVisual->SetWorldLocation(FMath::Lerp(CropVisualStart, Root, Reach));
		CropVisual->SetWorldScale3D(FVector(Scale));
		if (Scale <= 0.f) CropVisual->SetVisibility(false);
	}
}

void UFarmActionComponent::Preview(const FFarmFocus& Focus)
{
	// The harvested cell is already empty while the farmer is still lifting the plant.
	if (IsHarvesting() && CropVisual->GetStaticMesh())
	{
		Cursor->SetVisibility(false);
		if (Hint) Hint->ShowHint(TEXT("收获  +1"), FLinearColor(.65f, 1.f, .45f));
		return;
	}
	const bool bVisible = Focus.IsFarm() || Focus.bBlocked;
	Cursor->SetVisibility(bVisible);
	if (!bVisible)
	{
		if (Hint)
		{
			const FText Prompt = Farmer->InteractionComponent->GetCurrentInteractText();
			Hint->ShowHint(Prompt.IsEmpty() ? FString() : TEXT("E   ") + Prompt.ToString(), FLinearColor::White);
		}
		return;
	}
	const AFarmPlotActor* Plot = Focus.Plot.Get();
	const bool bWet = Plot && Plot->bWatered;
	const bool bFull = GetWorld()->GetTimeSeconds() < FullHintUntil && Focus.Action == EPlotAction::Harvest;
	const bool bReady = Focus.Action != EPlotAction::None && !bFull;
	FLinearColor Tint = bReady ? FLinearColor(1,.78f,.25f) : FLinearColor(1,.54f,.37f);
	if (bWet && !bReady) Tint = FLinearColor(.37f,.86f,1);
	if (CursorColor) CursorColor->SetVectorParameterValue(TEXT("BaseColor"), bReady ? FLinearColor(1.2f,.57f,.07f) :
		(bWet ? FLinearColor(.035f,.7f,1.3f) : FLinearColor(1.2f,.12f,.05f)));
	Cursor->SetWorldLocationAndRotation(Focus.Center + FVector(0,0,10),
		Focus.Field.IsValid() ? Focus.Field->GetActorRotation() : FRotator::ZeroRotator);

	FString Message;
	switch (Focus.Action)
	{
	case EPlotAction::Till: Message = TEXT("E   翻地"); break;
	case EPlotAction::Sow: Message = IsWorking() ? TEXT("播种中") : TEXT("E   播种"); break;
	case EPlotAction::Water: Message = TEXT("E   浇水"); break;
	case EPlotAction::Harvest:
		Message = bFull ? TEXT("背包已满，作物已保留") : IsWorking() ? TEXT("收获中") : TEXT("E   收获");
		break;
	default:
		if (Focus.bBlocked && Plot) Message = TEXT("靠近地块");
		else if (Focus.bBlocked) Message = TEXT("此处不可开垦");
		else if (!Plot || Plot->State == EPlotState::Raw) Message = TEXT("需要锄头");
		else if (Plot->State == EPlotState::Tilled) Message = TEXT("选择种子播种");
		else Message = bWet ? TEXT("今日已浇水") : TEXT("需要浇水");
	}
	if (Focus.Field.IsValid() && !Focus.bBlocked)
		Message = FString::Printf(TEXT("%c%d    ·    %s"), 'A'+Focus.Cell.Y, Focus.Cell.X+1, *Message);
	if (Hint) Hint->ShowHint(Message, Tint);
}

void UFarmActionComponent::Burst(EPlotAction Action, FVector Center)
{
	bWaterBurst = Action == EPlotAction::Water;
	BurstAge = 0;
	BurstEnd = Center + FVector(0,0,9);
	// Snapshot the outlet at ToolHit so the stream stays on the locked cell during recovery.
	static const FName Spout(TEXT("Spout"));
	BurstStart = bWaterBurst ? Farmer->ToolMesh->GetSocketLocation(Spout) : BurstEnd;
	Particles->SetVectorParameterValueOnMaterials(TEXT("BaseColor"),
		bWaterBurst ? FVector(.16,1.45,2.5) : FVector(.22,.085,.022));
}

void UFarmActionComponent::UpdateBurst(float DeltaTime)
{
	if (BurstAge < 0) return;
	BurstAge += DeltaTime;
	Particles->ClearInstances();
	if (BurstAge > .60f)
	{
		BurstAge = -1;
		return;
	}
	// Water falls from the nozzle. Soil starts and lands at ground level.
	const float Flight = bWaterBurst ? .25f : .4f;
	const double Arc = bWaterBurst ? FMath::Min(490.0 * Flight * Flight,
		FMath::Max(0.0, BurstStart.Z - BurstEnd.Z) * .8) : 78.0;
	for (int32 I = 0; I < 14; ++I)
	{
		const float T = (BurstAge - .014f*I) / Flight;
		if (T < 0 || T > 1) continue;
		const float Radius = bWaterBurst ? 4 + I * .95f : 12 + I * 1.6f;
		const FVector Scatter = FVector(FMath::Cos(I*2.4f), FMath::Sin(I*2.4f), 0) * Radius;
		const FVector Point = FMath::Lerp(BurstStart, BurstEnd + Scatter, T) + FVector(0, 0, Arc*T*(1-T));
		const float Size = (bWaterBurst ? 1.85f : 3.3f) * (1-T*.5f);
		Particles->AddInstance(FTransform(FQuat::Identity, Point, FVector(Size,Size,Size*1.3)),true);
	}
}
