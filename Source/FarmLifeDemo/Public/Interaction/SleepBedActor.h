#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "SleepBedActor.generated.h"

class UStaticMeshComponent;

/** A simple cube bed used by the sleep interaction. */
UCLASS()
class FARMLIFEDEMO_API ASleepBedActor : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ASleepBedActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bed")
	TObjectPtr<UStaticMeshComponent> BedMesh;

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FText GetInteractText_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
};
