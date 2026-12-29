#include "UI/SleepPromptWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

void USleepPromptWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true);

	// RebuildWidget reads the root before NativeConstruct runs.
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Canvas;

	USizeBox* PanelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	PanelSize->SetWidthOverride(360.0f);
	PanelSize->SetHeightOverride(150.0f);

	UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Background->SetBrushColor(FLinearColor(0.04f, 0.04f, 0.04f, 0.92f));
	Background->AddChild(Panel);
	PanelSize->AddChild(Background);

	UTextBlock* PromptText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	PromptText->SetText(FText::FromString(TEXT("是否睡觉？\n按 Y 确认，按 N 取消")));
	PromptText->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* TextSlot = Panel->AddChildToVerticalBox(PromptText))
	{
		TextSlot->SetPadding(FMargin(12.0f));
	}

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Panel->AddChild(Buttons);

	ConfirmButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	CancelButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	for (UButton* Button : {ConfirmButton.Get(), CancelButton.Get()})
	{
		UHorizontalBoxSlot* ButtonSlot = Buttons->AddChildToHorizontalBox(Button);
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ButtonSlot->SetPadding(FMargin(8.0f, 0.0f));
		Button->SetBackgroundColor(FLinearColor(0.12f, 0.12f, 0.12f));
	}

	UTextBlock* ConfirmText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ConfirmText->SetText(FText::FromString(TEXT("确认睡觉")));
	ConfirmText->SetJustification(ETextJustify::Center);
	ConfirmButton->AddChild(ConfirmText);

	UTextBlock* CancelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	CancelText->SetText(FText::FromString(TEXT("取消")));
	CancelText->SetJustification(ETextJustify::Center);
	CancelButton->AddChild(CancelText);

	ConfirmButton->OnClicked.AddDynamic(this, &USleepPromptWidget::HandleConfirmClicked);
	CancelButton->OnClicked.AddDynamic(this, &USleepPromptWidget::HandleCancelClicked);

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(PanelSize))
	{
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CanvasSlot->SetAutoSize(true);
		CanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
	}
}

FReply USleepPromptWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Y || InKeyEvent.GetKey() == EKeys::Enter)
	{
		HandleConfirmClicked();
		return FReply::Handled();
	}

	if (InKeyEvent.GetKey() == EKeys::N || InKeyEvent.GetKey() == EKeys::Escape)
	{
		HandleCancelClicked();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void USleepPromptWidget::HandleConfirmClicked()
{
	OnConfirmed.Broadcast();
}

void USleepPromptWidget::HandleCancelClicked()
{
	OnCanceled.Broadcast();
}
