// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EToolType.generated.h"

/** Tool identity on item assets. Append values to preserve existing Blueprint data. */
UENUM(BlueprintType)
enum class EToolType : uint8
{
	None         UMETA(DisplayName = "None"),
	Hoe          UMETA(DisplayName = "Hoe"),
	WateringCan  UMETA(DisplayName = "Watering Can"),
	Seed         UMETA(DisplayName = "Seed"),
	Sickle       UMETA(DisplayName = "Sickle"),
	Axe          UMETA(DisplayName = "Axe"),
	Pickaxe      UMETA(DisplayName = "Pickaxe"),
};
