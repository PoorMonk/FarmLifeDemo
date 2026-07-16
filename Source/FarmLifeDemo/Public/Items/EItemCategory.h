#pragma once

#include "CoreMinimal.h"
#include "EItemCategory.generated.h"

UENUM(BlueprintType)
enum class EItemCategory : uint8
{
	Misc     UMETA(DisplayName = "Misc"),
	Tool     UMETA(DisplayName = "Tool"),
	Seed     UMETA(DisplayName = "Seed"),
	Produce  UMETA(DisplayName = "Produce")
};