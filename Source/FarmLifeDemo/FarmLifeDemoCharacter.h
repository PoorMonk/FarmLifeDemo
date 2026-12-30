#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Tools/ToolHolder.h"
#include "FarmLifeDemoCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputComponent;
class UInputAction;
class UInputMappingContext;
class UStaticMeshComponent;
class UAnimMontage;
class UInteractionComponent;
class UInventoryComponent;
class UItemDataAsset;
class UHotbarWidget;
class UFarmActionComponent;
class USleepPromptWidget;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogFarmLifeDemoCharacter, Log, All);

UCLASS(config = Game)
class AFarmLifeDemoCharacter : public ACharacter, public IToolHolder
{
	GENERATED_BODY()

	// =========================================================================
	// 模板自带:相机
	// =========================================================================
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	// =========================================================================
	// 模板自带:输入
	// =========================================================================
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> LookAction;

public:
	AFarmLifeDemoCharacter();

	// =========================================================================
	// 交互(Round 1)
	// =========================================================================
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UFarmActionComponent> FarmActions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Interaction")
	TObjectPtr<UInputAction> IA_Interact;

	// =========================================================================
	// 时间 Debug(Round 2)
	// =========================================================================
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Time")
	TObjectPtr<UInputAction> IA_DebugAdvanceDay;

	// =========================================================================
	// 背包(Step 5)
	// =========================================================================
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot4;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot5;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot6;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot7;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot8;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_SelectSlot9;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Inventory")
	TObjectPtr<UInputAction> IA_ClearSlot;

	// =========================================================================
	// UI:热栏(Step 5 / Segment 3)
	// =========================================================================
	/** 热栏 WBP 类,在蓝图里指定为 WBP_Hotbar。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UHotbarWidget> HotbarWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UHotbarWidget> HotbarWidget;

	// =========================================================================
	// 视觉:工具持握(Step 4.5)
	// =========================================================================
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tools|Visual")
	TObjectPtr<UStaticMeshComponent> ToolMesh;

	UFUNCTION(BlueprintCallable, Category = "Tools|Visual")
	void UpdateToolMesh();

	UAnimMontage* GetToolUseMontage() const;

	/** Returns false when no montage is configured or playback failed. */
	UFUNCTION(BlueprintCallable, Category = "Tools|Visual")
	bool PlayToolUseMontage();

	/** AnimNotify_ToolHit 在 Montage 峰值帧调用,落实"敲击点"交互。 */
	UFUNCTION(BlueprintCallable, Category = "Tools|Visual")
	void OnToolHitNotify();

	UFUNCTION(BlueprintCallable, Category = "Sleep")
	void OpenSleepPrompt();

	// =========================================================================
	// IToolHolder(Step 5 重写)
	// =========================================================================
	virtual UItemDataAsset* GetCurrentItem_Implementation() const override;
	virtual bool ConsumeCurrentItem_Implementation(int32 Count) override;
	virtual int32 AwardItem_Implementation(UItemDataAsset* Item, int32 Count) override;

protected:
	virtual void BeginPlay() override;
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// 模板自带
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	// 交互
	void OnInteract(const FInputActionValue& Value);
	void ReleaseInteract(const FInputActionValue& Value);
	void ZoomIn();
	void ZoomOut();

	// 时间 Debug
	void OnDebugAdvanceDay(const FInputActionValue& Value);

	// 背包槽位输入(Step 5)
	void OnSelectSlot1(const FInputActionValue& Value);
	void OnSelectSlot2(const FInputActionValue& Value);
	void OnSelectSlot3(const FInputActionValue& Value);
	void OnSelectSlot4(const FInputActionValue& Value);
	void OnSelectSlot5(const FInputActionValue& Value);
	void OnSelectSlot6(const FInputActionValue& Value);
	void OnSelectSlot7(const FInputActionValue& Value);
	void OnSelectSlot8(const FInputActionValue& Value);
	void OnSelectSlot9(const FInputActionValue& Value);
	void OnClearSlot(const FInputActionValue& Value);

	// 背包 delegate 回调
	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleSelectedSlotChanged(int32 NewIndex);

	UFUNCTION()
	void ConfirmSleep();

	UFUNCTION()
	void CancelSleep();

	void SpawnSleepBedIfNeeded();

	UPROPERTY(Transient)
	TObjectPtr<USleepPromptWidget> SleepPrompt;

public:
	FORCEINLINE TObjectPtr<USpringArmComponent> GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE TObjectPtr<UCameraComponent> GetFollowCamera() const { return FollowCamera; }
};
