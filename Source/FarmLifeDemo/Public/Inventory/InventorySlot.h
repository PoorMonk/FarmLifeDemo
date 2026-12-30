#pragma once

#include "CoreMinimal.h"
#include "InventorySlot.generated.h"

class UItemDataAsset;

USTRUCT(BlueprintType)
struct FARMLIFEDEMO_API FInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	TObjectPtr<UItemDataAsset> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin = "0"))
	int32 Count = 0;

	FORCEINLINE bool IsEmpty() const { return Item == nullptr || Count <= 0; }

	FORCEINLINE void Clear()
	{
		Item = nullptr;
		Count = 0;
	}
};

USTRUCT(BlueprintType)
struct FARMLIFEDEMO_API FDefaultLoadoutEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "9"))
	int32 SlotIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UItemDataAsset> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1"))
	int32 Count = 1;
};
