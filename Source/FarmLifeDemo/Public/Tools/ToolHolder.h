#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ToolHolder.generated.h"

class UItemDataAsset;

UINTERFACE(MinimalAPI, Blueprintable)
class UToolHolder : public UInterface
{
	GENERATED_BODY()
};

/**
 * 持有背包的交互方(玩家、未来的 NPC)对 Plot / 牲畜 / 其他可交互对象暴露的接口。
 * 名字保留 ToolHolder 兼容已有代码,后续重命名为 IFarmInteractor。
 */
class FARMLIFEDEMO_API IToolHolder
{
	GENERATED_BODY()

public:
	/** 当前选中槽位的物品。空槽返回 nullptr。 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	UItemDataAsset* GetCurrentItem() const;

	/** 从当前选中槽消耗 Count 个,返回是否成功。 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	bool ConsumeCurrentItem(int32 Count);

	/** 把 Item × Count 加入背包,返回实际加入数量。 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	int32 AwardItem(UItemDataAsset* Item, int32 Count);
};