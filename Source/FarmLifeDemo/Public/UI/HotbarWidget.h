#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HotbarWidget.generated.h"

class UHorizontalBox;
class UHotbarSlotWidget;
class UInventoryComponent;

/**
 * 热栏容器。自动从 OwningPlayerPawn 上找 UInventoryComponent，
 * 订阅 OnInventoryChanged / OnSelectedSlotChanged，动态建 SlotCount 个格子。
 * WBP 派生类必须有名为 SlotContainer 的 HorizontalBox，并设置 SlotWidgetClass。
 */
UCLASS()
class FARMLIFEDEMO_API UHotbarWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> SlotContainer;

	/** 每个格子用的 WBP 类(在 WBP_Hotbar 里指定为 WBP_HotbarSlot)。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hotbar")
	TSubclassOf<UHotbarSlotWidget> SlotWidgetClass;

private:
	UPROPERTY(Transient)
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UHotbarSlotWidget>> SlotWidgets;

	void ResolveInventory();
	void RebuildSlots();
	void RefreshAllSlots();
	void RefreshSelection();

	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleSelectedSlotChanged(int32 NewIndex);
};
