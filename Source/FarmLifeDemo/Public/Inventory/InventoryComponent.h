#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/InventorySlot.h"
#include "InventoryComponent.generated.h"

class UItemDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSelectedSlotChanged, int32, NewIndex);

UCLASS(ClassGroup = (FarmLife), meta = (BlueprintSpawnableComponent))
class FARMLIFEDEMO_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 SlotCount = 10;

	/** 关卡开始时按此清单填充背包(SlotIndex 必须 < SlotCount)。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FDefaultLoadoutEntry> DefaultLoadout;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	TArray<FInventorySlot> Slots;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 SelectedSlotIndex = INDEX_NONE;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryChanged OnInventoryChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnSelectedSlotChanged OnSelectedSlotChanged;

	/** 加入物品,返回实际加入数量(可能因栈上限不足而少于请求值)。 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 AddItem(UItemDataAsset* Item, int32 Count = 1);

	/** 从指定槽消耗 Count 个,成功返回 true。 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveFromSlot(int32 SlotIndex, int32 Count = 1);

	/** 选中槽位。传入 INDEX_NONE(-1)或越界值都视为清空选中。 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SelectSlot(int32 NewIndex);

	/** Wrap through occupied slots. With nothing selected, start at the first or last item. */
	void CycleSlot(bool bForward);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	UItemDataAsset* GetSelectedItem() const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetSelectedCount() const;

protected:
	virtual void BeginPlay() override;

	void InitFromDefaultLoadout();
};
