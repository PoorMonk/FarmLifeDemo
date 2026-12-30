#include "Plot/FarmField.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Plot/FarmPlotActor.h"
#include "UObject/ConstructorHelpers.h"

AFarmField::AFarmField()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Meadow = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Meadow"));
	Meadow->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Grass(TEXT("/Game/Farm/Field/SM_Meadow"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Beds(TEXT("/Game/Farm/Field/SM_Furrows"));
	Meadow->SetStaticMesh(Grass.Object);
	// The authored northern fence faces +Y in Blender; FBX import mirrors that axis.
	Meadow->SetRelativeScale3D(FVector(1,-1,1));
	Meadow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Furrows = Beds.Object;

	auto Barrier = [this](FName Name, FVector Position, FVector Extent)
	{
		UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(Name);
		Box->SetupAttachment(RootComponent);
		Box->SetRelativeLocation(Position);
		Box->InitBoxExtent(Extent);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	};
	Barrier(TEXT("BackFence"), {1,247,41}, {242,9,41});
	Barrier(TEXT("SideFence"), {247,49,41}, {9,180,41});
	Barrier(TEXT("Oak"), {330,301,100}, {24,24,100});
	Barrier(TEXT("Ash"), {71,410,84}, {18,18,84});
	Barrier(TEXT("Maple"), {-214,378,100}, {24,24,100});
	Barrier(TEXT("Birch"), {386,-46,78}, {16,16,78});
}

FIntPoint AFarmField::CellAt(FVector Position) const
{
	const FVector P = GetActorTransform().InverseTransformPosition(Position);
	return {FMath::FloorToInt32(P.X / Spacing) + Side/2, FMath::FloorToInt32(P.Y / Spacing) + Side/2};
}

FVector AFarmField::Center(FIntPoint Cell) const
{
	return GetActorTransform().TransformPosition(FVector(
		(Cell.X - Side/2 + .5) * Spacing, (Cell.Y - Side/2 + .5) * Spacing, 2));
}

bool AFarmField::Contains(FIntPoint Cell)
{
	return Cell.X >= 0 && Cell.X < Side && Cell.Y >= 0 && Cell.Y < Side;
}

AFarmPlotActor* AFarmField::FindPlot(FIntPoint Cell) const
{
	AFarmPlotActor* Plot = Plots.FindRef(Cell);
	return IsValid(Plot) ? Plot : nullptr;
}

bool AFarmField::CanTill(FIntPoint Cell, const AActor* Farmer) const
{
	if (!Contains(Cell) || ExcludedCells.Contains(Cell) || FindPlot(Cell) ||
		!PlotClass || !Furrows || !SoilSurface) return false;

	const FVector P = Center(Cell);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(FieldSoil), false, Farmer);
	Query.AddIgnoredActor(this);
	const UWorld* World = GetWorld();
	// Check the footprint, not only the center. A raised road or building cannot be soil.
	for (const FVector& Offset : {FVector::ZeroVector, FVector(-44,-44,0), FVector(-44,44,0),
		FVector(44,44,0), FVector(44,-44,0)})
	{
		const FVector Point = P + GetActorQuat().RotateVector(Offset);
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, Point + FVector(0,0,75), Point - FVector(0,0,20),
			ECC_Visibility, Query) || !Hit.GetActor() || !Hit.GetActor()->IsA(SoilSurface) ||
			Hit.ImpactNormal.Z < 0.96 || FMath::Abs(Hit.ImpactPoint.Z - GetActorLocation().Z) > 5)
			return false;
	}
	return !World->OverlapBlockingTestByChannel(P + FVector(0,0,53), GetActorQuat(), ECC_Pawn,
		FCollisionShape::MakeBox(FVector(46,46,49)), Query);
}

bool AFarmField::Till(FIntPoint Cell, AActor* Farmer)
{
	if (!IsValid(Farmer) || !CanTill(Cell, Farmer)) return false;
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFarmPlotActor* Plot = GetWorld()->SpawnActor<AFarmPlotActor>(PlotClass, Center(Cell), GetActorRotation(), Params);
	if (!Plot) return false;
	if (!Plot->TryWork(Farmer, EPlotAction::Till))
	{
		Plot->Destroy();
		return false;
	}
	Plots.Add(Cell, Plot);
	return true;
}

void AFarmField::ClearHarvested(FIntPoint Cell)
{
	if (AFarmPlotActor* Plot = FindPlot(Cell); Plot && Plot->State == EPlotState::Raw)
	{
		Plots.Remove(Cell);
		Plot->Destroy();
	}
}

void AFarmField::EndPlay(const EEndPlayReason::Type Reason)
{
	for (auto& Entry : Plots)
	{
		if (IsValid(Entry.Value)) Entry.Value->Destroy();
	}
	Plots.Reset();
	Super::EndPlay(Reason);
}
