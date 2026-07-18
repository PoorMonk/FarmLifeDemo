#pragma once

#include "CoreMinimal.h"
#include "Items/ItemDataAsset.h"
#include "Tools/EToolType.h"
#include "ToolItemDataAsset.generated.h"

class UStaticMesh;
class UAnimMontage;

UCLASS(BlueprintType)
class FARMLIFEDEMO_API UToolItemDataAsset : public UItemDataAsset
{
	GENERATED_BODY()

public:
	UToolItemDataAsset()
	{
		Category = EItemCategory::Tool;
		bStackable = false;
		MaxStackSize = 1;
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool")
	EToolType ToolType = EToolType::None;

	/** 持有时显示在 hand_r_weapon_socket 的 Mesh。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool")
	TObjectPtr<UStaticMesh> HeldMesh;
	
	/** 握持时相对 hand_r_weapon_socket 的偏移(位置/旋转/缩放),每把工具单独调。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool")
	FTransform HeldOffset;

	/** 使用时播放的 Montage,空则不播。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool")
	TObjectPtr<UAnimMontage> UseMontage;
};