#include "UI/FarmHintWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"

void UFarmHintWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	auto* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(.012f, .034f, .024f, .91f));
	Panel->SetPadding(FMargin(21, 9));
	Caption = WidgetTree->ConstructWidget<UTextBlock>();
	auto Font = Caption->GetFont();
	Font.Size = 17;
	Caption->SetFont(Font);
	Panel->SetContent(Caption);
	auto* Layout = Canvas->AddChildToCanvas(Panel);
	Layout->SetAnchors(FAnchors(.5f, 1.f));
	Layout->SetAlignment(FVector2D(.5,1));
	Layout->SetPosition(FVector2D(0,-125));
	Layout->SetAutoSize(true);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFarmHintWidget::ShowHint(const FString& Message, FLinearColor Tint)
{
	if (LastMessage == Message && LastTint == Tint) return;
	LastMessage = Message;
	LastTint = Tint;
	if (Message.IsEmpty())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	Caption->SetColorAndOpacity(FSlateColor(Tint));
	Caption->SetText(FText::FromString(Message));
	SetVisibility(ESlateVisibility::HitTestInvisible);
}
