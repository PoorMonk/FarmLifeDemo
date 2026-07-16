#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Items/EItemCategory.h"
#include "ItemDataAsset.generated.h"

class UTexture2D;

/**
 * 所有可入背包物品的统一基类。
 * Abstract: 不能直接创建实例,必须选具体子类(UToolItemDataAsset / UCropDataAsset / 或将来扩展)。
 * Produce 类物品例外: 直接以 UItemDataAsset 实例形式存在(本类的 Abstract 标记会阻止编辑器创建,
 * 因此 Produce 物品需要去掉 Abstract 或用一个 UProduceItemDataAsset 子类。本轮先用方案 A: 去掉 Abstract。
 * 见下方说明。)
 */
UCLASS(BlueprintType)
class FARMLIFEDEMO_API UItemDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EItemCategory Category = EItemCategory::Misc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	bool bStackable = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStackSize = 99;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("Item"), ItemId);
	}
};