#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifyToolHit.h"
#include "Crop/CropDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "FarmLifeDemo/FarmLifeDemoCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Inventory/InventoryComponent.h"
#include "Items/ToolItemDataAsset.h"
#include "Plot/FarmActionComponent.h"
#include "Plot/FarmField.h"
#include "Time/TimeSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFarmFieldTest, "FarmLifeDemo.Field.WorkAndHarvest",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFarmFieldTest::RunTest(const FString& Parameters)
{
	// Exercise a fresh L_Farm client. This test changes its clock, plots and loadout.
	UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	auto* Farmer = Player ? Cast<AFarmLifeDemoCharacter>(Player->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Farm player"), Farmer)) return false;
	TActorIterator<AFarmField> Fields(World);
	if (!TestTrue(TEXT("Sample field loaded"), !!Fields)) return false;
	AFarmField* Field = *Fields;
	UInventoryComponent* Bag = Farmer->Inventory;
	UFarmActionComponent* Actions = Farmer->FarmActions;
	if (!TestTrue(TEXT("Input and the field preview use the player's own component"),
		IsValid(Actions) && Actions->GetOwner() == Farmer &&
		Actions == Farmer->FindComponentByClass<UFarmActionComponent>())) return false;
	auto* Clock = World->GetGameInstance()->GetSubsystem<UTimeSubsystem>();
	if (!TestNotNull(TEXT("Farm clock"), Clock) || !TestEqual(TEXT("Hotbar size"), Bag->Slots.Num(), 10)) return false;
	auto* Seed = Cast<UCropDataAsset>(Bag->Slots[2].Item);
	if (!TestNotNull(TEXT("Carrot seeds"), Seed) || !TestNotNull(TEXT("Produce"), Seed->ProduceItem.Get()) ||
		!TestEqual(TEXT("Growth stages"), Seed->GrowthStageMeshes.Num(), 4)) return false;
	if (!TestNotNull(TEXT("Sow montage"), Seed->UseMontage.Get()) ||
		!TestNotNull(TEXT("Harvest montage"), Seed->HarvestMontage.Get())) return false;
	TestTrue(TEXT("Sow and harvest use different clips"), Seed->UseMontage != Seed->HarvestMontage);
	auto CheckHit = [this](const UAnimMontage* Clip)
	{
		// Work checks send the hit directly, so verify the animation also supplies it.
		int32 HitCount = 0;
		for (const FAnimNotifyEvent& Event : Clip->Notifies)
		{
			if (Event.Notify && Event.Notify->IsA<UAnimNotifyToolHit>())
			{
				++HitCount;
				TestTrue(*FString::Printf(TEXT("%s hit inside playback"), *Clip->GetName()),
					Event.GetTriggerTime() > 0.f && Event.GetTriggerTime() < Clip->GetPlayLength());
			}
		}
		TestEqual(*FString::Printf(TEXT("Exactly one hit in %s"), *Clip->GetName()), HitCount, 1);
	};
	CheckHit(Seed->UseMontage);
	CheckHit(Seed->HarvestMontage);

	TestEqual(TEXT("Starting seed quantity"), Bag->Slots[2].Count, 5);
	TSet<const UStaticMesh*> Meshes;
	TSet<const UTexture2D*> Icons;
	TSet<FName> ItemIDs;
	auto CheckTool = [&](int32 Slot, EToolType Type)
	{
		const auto* Tool = Cast<UToolItemDataAsset>(Bag->Slots[Slot].Item);
		const FString Label = FString::Printf(TEXT("Starting tool in slot %d"), Slot + 1);
		if (!TestTrue(*Label, Tool && Tool->ToolType == Type && Tool->Category == EItemCategory::Tool &&
			Bag->Slots[Slot].Count == 1 && !Tool->bStackable && Tool->MaxStackSize == 1)) return;
		Bag->SelectSlot(Slot);
		TestTrue(TEXT("Distinct equipment ID, model and icon"), !Tool->ItemId.IsNone() && Tool->HeldMesh &&
			Tool->Icon && !ItemIDs.Contains(Tool->ItemId) && !Meshes.Contains(Tool->HeldMesh.Get()) &&
			!Icons.Contains(Tool->Icon.Get()));
		ItemIDs.Add(Tool->ItemId);
		Meshes.Add(Tool->HeldMesh.Get());
		Icons.Add(Tool->Icon.Get());
		TestTrue(TEXT("Selected tool uses its own grip"), Farmer->ToolMesh->IsVisible() &&
			Farmer->ToolMesh->GetStaticMesh() == Tool->HeldMesh.Get() &&
			Farmer->ToolMesh->GetRelativeTransform().Equals(Tool->HeldOffset));
		if (Type != EToolType::Hoe && Type != EToolType::WateringCan)
		{
			TestTrue(TEXT("Gathering tools cannot till, plant or water"),
				AFarmPlotActor::ActionFor(EPlotState::Raw, false, Tool) == EPlotAction::None &&
				AFarmPlotActor::ActionFor(EPlotState::Tilled, false, Tool) == EPlotAction::None &&
				AFarmPlotActor::ActionFor(EPlotState::Seeded, false, Tool) == EPlotAction::None);
		}
	};
	CheckTool(0, EToolType::Hoe);
	CheckTool(1, EToolType::WateringCan);
	CheckTool(3, EToolType::Sickle);
	CheckTool(4, EToolType::Axe);
	CheckTool(5, EToolType::Pickaxe);

	Bag->SelectSlot(0);
	TestTrue(TEXT("Hoe in hand"), Farmer->ToolMesh->IsVisible() && Farmer->ToolMesh->GetStaticMesh());
	const UAnimMontage* Hoe = Farmer->GetToolUseMontage();
	if (!TestNotNull(TEXT("Hoe montage"), Hoe)) return false;
	CheckHit(Hoe);
	TestTrue(TEXT("Tool attached to a valid hand socket"),
		Farmer->GetMesh()->DoesSocketExist(Farmer->ToolMesh->GetAttachSocketName()));
	const FIntPoint First(0,0);
	const FIntPoint Next(1,0);
	const FVector Corner = Field->Center(First) - FVector(50,50,0);
	TestTrue(TEXT("Inclusive left edge"), Field->CellAt(Corner) == First);
	TestFalse(TEXT("Outside left edge"), Field->Till(Field->CellAt(Corner - FVector(.1,0,0)), Farmer));
	TestFalse(TEXT("Exclusive far edge"), Field->Till(Field->CellAt(Corner + FVector(0,400,0)), Farmer));
	for (int32 I = 0; I < 16; ++I)
	{
		const FIntPoint Cell(I % 4, I / 4);
		TestTrue(TEXT("Center snaps to its own cell"), Field->CellAt(Field->Center(Cell)) == Cell);
		TestTrue(*FString::Printf(TEXT("Free soil %s"), *Cell.ToString()), Field->CanTill(Cell, Farmer));
	}
	Field->ExcludedCells.Add(First);
	TestFalse(TEXT("Path is protected"), Field->Till(First, Farmer));
	Field->ExcludedCells.Remove(First);

	// A small obstruction only at the corner must also prevent digging.
	UBoxComponent* Obstacle = NewObject<UBoxComponent>(World->GetWorldSettings());
	Obstacle->SetWorldLocation(Corner + FVector(6,6,12));
	Obstacle->InitBoxExtent(FVector(5,5,12));
	Obstacle->SetCollisionProfileName(TEXT("BlockAll"));
	Obstacle->RegisterComponent();
	TestFalse(TEXT("Corner obstruction blocks till"), Field->Till(First, Farmer));
	Obstacle->DestroyComponent();

	auto Aim = [Field, Farmer](FIntPoint Cell)
	{
		Farmer->SetActorLocationAndRotation(Field->Center(Cell) + FVector(0,-100,96), FRotator(0,90,0));
	};
	auto Tap = [Actions]()
	{
		Actions->Press();
		Actions->Release();
	};
	Aim(First);
	TestTrue(TEXT("Grid takes priority near the bed"), Actions->Resolve().Cell == First);
	Tap();
	TestTrue(TEXT("Tap waits for animation"), Actions->IsWorking());
	Bag->SelectSlot(1);
	Farmer->OnToolHitNotify();
	TestNull(TEXT("Switching tools cancels a swing"), Field->FindPlot(First));

	Bag->SelectSlot(0);
	Tap();
	UAnimInstance* Anim = Farmer->GetMesh()->GetAnimInstance();
	if (!TestNotNull(TEXT("Animation instance"), Anim)) return false;
	const auto* Interrupted = Anim->GetActiveInstanceForMontage(Hoe);
	if (!TestNotNull(TEXT("Active hoe swing"), Interrupted)) return false;
	const int32 OldID = Interrupted->GetInstanceID();
	Anim->Montage_Stop(0.f);
	Actions->Hit(OldID);
	Farmer->OnToolHitNotify();
	TestNull(TEXT("Interrupted swing cannot commit"), Field->FindPlot(First));
	Tap();
	Actions->Hit(OldID);
	TestTrue(TEXT("Late hit cannot consume the next swing"), Actions->IsWorking() && !Field->FindPlot(First));
	Aim({3,3});
	Farmer->OnToolHitNotify();
	TestNull(TEXT("Leaving range cancels a swing"), Field->FindPlot(First));

	Aim(First);
	Tap();
	Farmer->SetActorRotation(FRotator(0,45,0));
	TestTrue(TEXT("Preview would now target neighbour"), Actions->Resolve().Cell == Next);
	// A slow frame can start normal blend-out before UE dispatches the queued notify.
	auto* Swing = Anim->GetActiveInstanceForMontage(Hoe);
	if (!TestNotNull(TEXT("New hoe swing"), Swing)) return false;
	const int32 SwingID = Swing->GetInstanceID();
	Swing->Stop(FAlphaBlend(.1f), false);
	TestNull(TEXT("Blending out removes the active instance"), Anim->GetActiveInstanceForMontage(Hoe));
	Actions->Hit(SwingID);
	AFarmPlotActor* Plot = Field->FindPlot(First);
	if (!TestNotNull(TEXT("Turning preserves the original target"), Plot)) return false;
	TestNull(TEXT("Neighbour unchanged"), Field->FindPlot(Next));
	TestFalse(TEXT("Cannot till twice"), Field->Till(First, Farmer));
	TestTrue(TEXT("Same plot after second attempt"), Plot == Field->FindPlot(First));
	TestTrue(TEXT("Tilled mesh loaded"), Plot->PlotMesh->GetStaticMesh() == Field->Furrows);
	Bag->SelectSlot(2);
	TestFalse(TEXT("Seed selection releases the grip"), Farmer->ToolMesh->IsVisible());
	Aim(First);
	const int32 Seeds = Bag->GetSelectedCount();
	Tap();
	TestTrue(TEXT("Sowing waits for the seed to land"), Actions->IsWorking() &&
		Farmer->GetMesh()->GetAnimInstance()->GetCurrentActiveMontage() == Seed->UseMontage &&
		Plot->State == EPlotState::Tilled && Bag->GetSelectedCount() == Seeds);
	Bag->SelectSlot(1);
	Farmer->OnToolHitNotify();
	Bag->SelectSlot(2);
	TestTrue(TEXT("Cancelled sow costs nothing"), !Actions->IsWorking() &&
		Plot->State == EPlotState::Tilled && Bag->GetSelectedCount() == Seeds);
	Bag->Slots[2].Count = 0;
	Tap();
	Farmer->OnToolHitNotify();
	TestTrue(TEXT("Failed debit leaves empty soil"), Plot->State == EPlotState::Tilled && !Plot->Crop);
	Bag->Slots[2].Count = Seeds;
	Tap();
	Tap();
	Farmer->OnToolHitNotify();
	Farmer->OnToolHitNotify();
	TestEqual(TEXT("One seed spent"), Bag->GetSelectedCount(), Seeds-1);
	TestTrue(TEXT("Seeded"), Plot->State == EPlotState::Seeded && Plot->Crop == Seed);
	Clock->AdvanceDay();
	TestEqual(TEXT("Missed watering stalls growth"), Plot->GrowthProgress, 0);
	Bag->SelectSlot(1);
	TestTrue(TEXT("Watering can has an outlet"), Farmer->ToolMesh->IsVisible() &&
		Farmer->ToolMesh->DoesSocketExist(TEXT("Spout")));
	const UAnimMontage* Pour = Farmer->GetToolUseMontage();
	if (!TestNotNull(TEXT("Pour montage"), Pour)) return false;
	CheckHit(Pour);
	for (const FAnimNotifyEvent& Event : Pour->Notifies)
	{
		if (Event.Notify && Event.Notify->IsA<UAnimNotifyToolHit>())
		{
			TestTrue(TEXT("Water starts at peak tilt"), FMath::IsNearlyEqual(Event.GetTriggerTime(), 1.2f, .001f));
		}
	}
	for (int32 Stage = 0; Stage <= 3; ++Stage)
	{
		UStaticMesh* Mesh = Plot->CropMesh->GetStaticMesh();
		if (!TestNotNull(TEXT("Crop mesh"), Mesh)) return false;
		TestEqual(TEXT("Stage model"), Mesh->GetName(), FString::Printf(TEXT("SM_Carrot_%d"), Stage));
		TestTrue(TEXT("No premature maturity"), (Plot->State == EPlotState::Mature) == (Stage == 3));
		TestFalse(TEXT("Water reset"), Plot->bWatered);
		if (Stage == 3) break;
		Tap();
		TestFalse(TEXT("Not wet before notify"), Plot->bWatered);
		Farmer->OnToolHitNotify();
		Farmer->OnToolHitNotify();
		TestTrue(TEXT("Watered"), Plot->bWatered);
		TestFalse(TEXT("No second watering"), Plot->TryWork(Farmer, EPlotAction::Water));
		Clock->AdvanceDay();
		TestEqual(TEXT("One step per watered day"), Plot->GrowthProgress, Stage+1);
	}

	Tap();
	TestTrue(TEXT("Harvest puts away the can and waits for the pull"), Actions->IsHarvesting() &&
		Actions->IsWorking() && !Farmer->ToolMesh->IsVisible() &&
		Farmer->GetMesh()->GetAnimInstance()->GetCurrentActiveMontage() == Seed->HarvestMontage);
	Actions->Cancel();
	Farmer->OnToolHitNotify();
	TestTrue(TEXT("Interrupted harvest restores the can and leaves the plant"), !Actions->IsHarvesting() &&
		Farmer->ToolMesh->IsVisible() && Field->FindPlot(First) == Plot && Plot->State == EPlotState::Mature);
	Bag->SelectSlot(INDEX_NONE);
	TestFalse(TEXT("Empty hands hide the tool"), Farmer->ToolMesh->IsVisible());
	for (FInventorySlot& Slot : Bag->Slots)
	{
		if (Slot.IsEmpty()) Slot = Bag->Slots[0];
	}
	Tap();
	Farmer->OnToolHitNotify();
	TestTrue(TEXT("Full bag preserves mature crop"), Plot == Field->FindPlot(First) &&
		Plot->State == EPlotState::Mature && Plot->Crop == Seed && Plot->CropMesh->IsVisible());
	Bag->Slots.Last().Clear();
	Tap();
	TestTrue(TEXT("Empty hand reaches before collecting"), Actions->IsWorking() &&
		Actions->IsHarvesting() && Plot->CropMesh->IsVisible() && Bag->Slots.Last().IsEmpty());
	Farmer->OnToolHitNotify();
	Farmer->OnToolHitNotify();
	TestTrue(TEXT("One carrot awarded"), Bag->Slots.Last().Item == Seed->ProduceItem && Bag->Slots.Last().Count == 1);
	TestNull(TEXT("Harvest releases cell"), Field->FindPlot(First));
	Bag->SelectSlot(0);
	TestTrue(TEXT("Can re-till right away"), Field->Till(First, Farmer));
	return true;
}
#endif
