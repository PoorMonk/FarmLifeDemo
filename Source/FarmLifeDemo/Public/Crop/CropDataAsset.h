#pragma once

#include "CoreMinimal.h"
#include "Items/ItemDataAsset.h"
#include "CropDataAsset.generated.h"

class UStaticMesh;

UCLASS(BlueprintType)
class FARMLIFEDEMO_API UCropDataAsset : public UItemDataAsset
{
	GENERATED_BODY()

public:
	UCropDataAsset()
	{
		Category = EItemCategory::Seed;
		bStackable = true;
		MaxStackSize = 99;
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop", meta = (ClampMin = "1"))
	int32 GrowthDaysRequired = 3;

	/** 阶段表现,从早到晚。Mature 时强制取最后一项。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop")
	TArray<TObjectPtr<UStaticMesh>> GrowthStageMeshes;

	/** 收获时落进背包的产物,例如 DA_Item_Carrot。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop")
	TObjectPtr<UItemDataAsset> ProduceItem;
	
	/** 使用(种植)时播放的 Montage,空则不播。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop")
	TObjectPtr<UAnimMontage> UseMontage;

	/** Selected from the mature plant, independent of the equipped item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crop")
	TObjectPtr<UAnimMontage> HarvestMontage;
};
