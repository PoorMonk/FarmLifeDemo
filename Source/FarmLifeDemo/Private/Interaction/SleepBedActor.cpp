#include "Interaction/SleepBedActor.h"

#include "Components/StaticMeshComponent.h"
#include "FarmLifeDemo/FarmLifeDemoCharacter.h"
#include "UObject/ConstructorHelpers.h"

ASleepBedActor::ASleepBedActor()
{
	PrimaryActorTick.bCanEverTick = false;

	BedMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedMesh"));
	SetRootComponent(BedMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(
		TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		BedMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	// A wide, low cube reads as a simple bed and remains usable as an interactable.
	BedMesh->SetRelativeScale3D(FVector(1.6f, 0.9f, 0.35f));
	BedMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BedMesh->SetCollisionObjectType(ECC_GameTraceChannel1);
	BedMesh->SetCollisionResponseToAllChannels(ECR_Block);
	BedMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap);
	BedMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	BedMesh->SetGenerateOverlapEvents(true);
}

bool ASleepBedActor::CanInteract_Implementation(AActor* Interactor) const
{
	return IsValid(Interactor);
}

FText ASleepBedActor::GetInteractText_Implementation() const
{
	return FText::FromString(TEXT("睡觉"));
}

void ASleepBedActor::Interact_Implementation(AActor* Interactor)
{
	if (AFarmLifeDemoCharacter* Character = Cast<AFarmLifeDemoCharacter>(Interactor))
	{
		Character->OpenSleepPrompt();
	}
}
