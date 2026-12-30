#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Plot/FarmPlotActor.h"
#include "FarmActionComponent.generated.h"

class AFarmField;
class AFarmLifeDemoCharacter;
class UAnimMontage;
class UFarmHintWidget;
class UInstancedStaticMeshComponent;
class UItemDataAsset;
class UMaterialInstanceDynamic;

struct FFarmFocus
{
	TWeakObjectPtr<AFarmField> Field;
	FIntPoint Cell = FIntPoint::NoneValue;
	TWeakObjectPtr<AFarmPlotActor> Plot;
	FVector Center = FVector::ZeroVector;
	EPlotAction Action = EPlotAction::None;
	bool bBlocked = false;
	bool IsFarm() const { return Field.IsValid() || Plot.IsValid(); }
	bool SameCell(const FFarmFocus& Other) const;
};

/** Select once on press and commit only the selected operation at the tool notify. */
UCLASS()
class FARMLIFEDEMO_API UFarmActionComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UFarmActionComponent();
	bool Press();
	void Release();
	void Cancel();
	void Hit(int32 NotifyInstanceID = INDEX_NONE);
	FFarmFocus Resolve() const;
	bool IsWorking() const { return Pending.Action != EPlotAction::None; }
	bool IsHolding() const { return bHeld; }
	bool IsHarvesting() const { return WorkingAction == EPlotAction::Harvest; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

private:
	void Start(const FFarmFocus& Focus);
	void MontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 InstanceID);
	int32 WorkingInstanceID = INDEX_NONE;
	void Preview(const FFarmFocus& Focus);
	void UpdateBurst(float DeltaTime);
	void Burst(EPlotAction Action, FVector Center);
	void ResetCropVisual();
	void UpdateCropVisual(float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<AFarmLifeDemoCharacter> Farmer;
	UPROPERTY(Transient)
	TObjectPtr<UFarmHintWidget> Hint;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cursor;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CursorColor;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Particles;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CropVisual;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CursorMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> DropMesh;
	TArray<TWeakObjectPtr<AFarmField>> Fields;
	FFarmFocus Pending;
	FFarmFocus LastWorked;
	TWeakObjectPtr<UItemDataAsset> LockedItem;
	TWeakObjectPtr<UAnimMontage> WorkingMontage;
	// The hand may still be lifting the crop after the pending transaction has committed.
	EPlotAction WorkingAction = EPlotAction::None;
	float SowHitTime = 0.f;
	float LiftAge = 0.f;
	FVector CropVisualStart = FVector::ZeroVector;
	int32 LockedSlot = INDEX_NONE;
	bool bHeld = false;
	double NextActionTime = 0;
	double FullHintUntil = 0;
	float BurstAge = -1.f;
	bool bWaterBurst = false;
	FVector BurstStart;
	FVector BurstEnd;
};
