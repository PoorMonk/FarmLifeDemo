#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FarmLifeDemo/FarmLifeDemoCharacter.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/InteractionComponent.h"
#include "Time/TimeSubsystem.h"
#include "UI/SleepPromptWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSleepPromptTest, "FarmLifeDemo.UI.SleepPrompt",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSleepPromptTest::RunTest(const FString& Parameters)
{
	// Run in a fresh -game session on L_Farm. Confirming sleep advances this session's clock.
	UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	AFarmLifeDemoCharacter* Farmer = Player ? Cast<AFarmLifeDemoCharacter>(Player->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Farm player"), Farmer) || !TestTrue(TEXT("Slate ready"), FSlateApplication::IsInitialized()))
	{
		return false;
	}

	UTimeSubsystem* Time = World->GetGameInstance()->GetSubsystem<UTimeSubsystem>();
	if (!TestNotNull(TEXT("Farm clock"), Time))
	{
		return false;
	}
	const int32 StartDay = Time->GetCurrentDay();
	TArray<UUserWidget*> Prompts;
	for (const FKey& Key : {EKeys::N, EKeys::Y})
	{
		Farmer->OpenSleepPrompt();
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Prompts, USleepPromptWidget::StaticClass(), true);
		if (!TestEqual(TEXT("One prompt on screen"), Prompts.Num(), 1))
		{
			return false;
		}
		// An empty Slate spacer can take focus even when the UMG root was created too late.
		const UWidget* Root = Prompts[0]->GetRootWidget();
		TestTrue(TEXT("Root has a live Slate widget"), Root && Root->GetCachedWidget().IsValid());
		TestFalse(TEXT("Interaction paused"), Farmer->InteractionComponent->bInteractionEnabled);

		FSlateApplication& Slate = FSlateApplication::Get();
		const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
		TestTrue(TEXT("Prompt handled the key"), Slate.ProcessKeyDownEvent(Event));
		Slate.ProcessKeyUpEvent(Event);

		TestFalse(TEXT("Prompt dismissed"), Prompts[0]->IsInViewport());
		TestTrue(TEXT("Interaction restored"), Farmer->InteractionComponent->bInteractionEnabled);
		TestEqual(TEXT("Only confirmation advances the day"), Time->GetCurrentDay(), StartDay + (Key == EKeys::Y ? 1 : 0));
	}
	return true;
}

#endif
