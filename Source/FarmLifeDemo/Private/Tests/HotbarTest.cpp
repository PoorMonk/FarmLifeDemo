#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FarmLifeDemo/FarmLifeDemoCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputKeyEventArgs.h"
#include "Inventory/InventoryComponent.h"
#include "Items/ItemDataAsset.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotbarTest, "FarmLifeDemo.Inventory.CycleSlot",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FHotbarTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Bag = NewObject<UInventoryComponent>();
	Bag->CycleSlot(true);
	TestEqual(TEXT("Before initialization"), Bag->SelectedSlotIndex, INDEX_NONE);

	Bag->Slots.SetNum(6);
	auto Scroll = [this, Bag](bool bForward, int32 Expected, const TCHAR* Label)
	{
		Bag->CycleSlot(bForward);
		TestEqual(Label, Bag->SelectedSlotIndex, Expected);
	};
	Scroll(false, INDEX_NONE, TEXT("All slots empty"));
	for (int32 Index : {1, 3, 4})
	{
		Bag->Slots[Index].Item = NewObject<UItemDataAsset>();
		Bag->Slots[Index].Count = 1;
	}
	Scroll(true, 1, TEXT("Forward from empty hands starts at first item"));
	Scroll(true, 3, TEXT("Skip internal gap"));
	Scroll(false, 1, TEXT("Skip gap in reverse"));
	Scroll(false, 4, TEXT("Wrap to last item"));
	Scroll(true, 1, TEXT("Wrap to first item"));
	Bag->SelectSlot(INDEX_NONE);
	Scroll(false, 4, TEXT("Backward from empty hands starts at last item"));
	Bag->RemoveFromSlot(4, 1);
	Scroll(false, 3, TEXT("Continue from a depleted slot"));
	Bag->RemoveFromSlot(1, 1);
	Scroll(true, 3, TEXT("Keep the only item selected"));
	Bag->RemoveFromSlot(3, 1);
	Scroll(true, INDEX_NONE, TEXT("Clear selection when nothing remains"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotbarInputTest, "FarmLifeDemo.Inventory.WheelInput",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FHotbarInputTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	auto* Farmer = Player ? Cast<AFarmLifeDemoCharacter>(Player->GetPawn()) : nullptr;
	if (!TestTrue(TEXT("Local farm input"), Farmer && Farmer->InputComponent && Player->PlayerInput)) return false;
	UInventoryComponent* Bag = Farmer->Inventory;
	USpringArmComponent* Boom = Farmer->GetCameraBoom();
	const int32 OriginalSlot = Bag->SelectedSlotIndex;
	const float OriginalZoom = Boom->TargetArmLength;
	Bag->SelectSlot(0);
	Boom->TargetArmLength = 400.f;

	auto TickInput = [Player, Farmer]()
	{
		Player->PlayerInput->ProcessInputStack({Farmer->InputComponent.Get()}, 1.f / 60.f, false);
	};
	// FSceneViewport delivers both wheel events before the next input tick.
	// Input.-key would also flush the held Ctrl key.
	auto Wheel = [Player, &TickInput](FKey Key)
	{
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.f));
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 1.f));
		TickInput();
	};
	Wheel(EKeys::MouseScrollDown);
	TestEqual(TEXT("Down advances one slot"), Bag->SelectedSlotIndex, 1);
	TestEqual(TEXT("Scrolling keeps the camera still"), Boom->TargetArmLength, 400.f);
	for (const FKey& Ctrl : {EKeys::LeftControl, EKeys::RightControl})
	{
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(Ctrl, IE_Pressed, 1.f));
		TickInput();
		Wheel(EKeys::MouseScrollUp);
		TestTrue(TEXT("Ctrl+up zooms in only"), Boom->TargetArmLength < 400.f && Bag->SelectedSlotIndex == 1);
		Wheel(EKeys::MouseScrollDown);
		TestTrue(TEXT("Ctrl+down zooms out only"), Boom->TargetArmLength == 400.f && Bag->SelectedSlotIndex == 1);
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(Ctrl, IE_Released, 0.f));
		TickInput();
	}
	Wheel(EKeys::MouseScrollUp);
	TestEqual(TEXT("Up after releasing Ctrl goes back one slot"), Bag->SelectedSlotIndex, 0);
	const FKey SlotKeys[] = {
		EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five,
		EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero
	};
	Bag->SelectSlot(INDEX_NONE);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SlotKeys); ++Index)
	{
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(SlotKeys[Index], IE_Pressed, 1.f));
		TickInput();
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(SlotKeys[Index], IE_Released, 0.f));
		TickInput();
		TestEqual(*SlotKeys[Index].ToString(), Bag->SelectedSlotIndex, Index);
	}
	Wheel(EKeys::MouseScrollDown);
	TestEqual(TEXT("Wheel wraps from the tenth slot"), Bag->SelectedSlotIndex, 0);
	Bag->SelectSlot(OriginalSlot);
	Boom->TargetArmLength = OriginalZoom;
	return true;
}

#endif
