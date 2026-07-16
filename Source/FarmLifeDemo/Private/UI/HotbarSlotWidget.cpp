#include "UI/HotbarSlotWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Inventory/InventorySlot.h"
#include "Items/ItemDataAsset.h"

void UHotbarSlotWidget::SetSlot(const FInventorySlot& InventorySlot)
{
	const bool bHasItem = !InventorySlot.IsEmpty();

	if (Icon)
	{
		if (bHasItem && InventorySlot.Item->Icon)
		{
			Icon->SetBrushFromTexture(InventorySlot.Item->Icon);
			Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Icon->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (CountText)
	{
		// 只有堆叠数 > 1 才显示数字，避免每个格子都写个 "1"
		if (bHasItem && InventorySlot.Count > 1)
		{
			CountText->SetText(FText::AsNumber(InventorySlot.Count));
			CountText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			CountText->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void UHotbarSlotWidget::SetSelected(bool bSelected)
{
	if (SelectionBorder)
	{
		SelectionBorder->SetBrushColor(bSelected ? SelectedColor : NormalColor);
	}
}
