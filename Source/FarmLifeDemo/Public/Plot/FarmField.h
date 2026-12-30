#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FarmField.generated.h"

class AFarmPlotActor;
class UStaticMesh;
class UStaticMeshComponent;

/** A level-placed patch. Only successfully tilled cells own a plot actor. */
UCLASS()
class FARMLIFEDEMO_API AFarmField : public AActor
{
	GENERATED_BODY()
public:
	AFarmField();
	static constexpr int32 Side = 4;
	static constexpr double Spacing = 100.0;

	FIntPoint CellAt(FVector WorldPosition) const;
	FVector Center(FIntPoint Cell) const;
	static bool Contains(FIntPoint Cell);
	bool CanTill(FIntPoint Cell, const AActor* Farmer) const;
	AFarmPlotActor* FindPlot(FIntPoint Cell) const;
	bool Till(FIntPoint Cell, AActor* Farmer);
	void ClearHarvested(FIntPoint Cell);

	UPROPERTY(VisibleAnywhere, Category="Field")
	TObjectPtr<UStaticMeshComponent> Meadow;

	UPROPERTY(EditInstanceOnly, Category="Field")
	TSubclassOf<AFarmPlotActor> PlotClass;

	UPROPERTY(EditInstanceOnly, Category="Field")
	TSubclassOf<AActor> SoilSurface;

	UPROPERTY(EditInstanceOnly, Category="Field")
	TSet<FIntPoint> ExcludedCells;

	UPROPERTY(VisibleAnywhere, Category="Field")
	TObjectPtr<UStaticMesh> Furrows;

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY(Transient)
	TMap<FIntPoint, TObjectPtr<AFarmPlotActor>> Plots;
};
