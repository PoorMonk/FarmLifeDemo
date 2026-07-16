#include "UI/HotbarWidget.h"

#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "GameFramework/Pawn.h"
#include "UI/HotbarSlotWidget.h"
#include "Inventory/InventoryComponent.h"

void UHotbarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ResolveInventory();

	if (Inventory)
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UHotbarWidget::HandleInventoryChanged);
		Inventory->OnSelectedSlotChanged.AddUniqueDynamic(this, &UHotbarWidget::HandleSelectedSlotChanged);
	}

	RebuildSlots();

	// Inventory::BeginPlay 早在 Widget 创建前就广播过初始状态，这里主动补一次全量刷新。
	RefreshAllSlots();
	RefreshSelection();
}

void UHotbarWidget::NativeDestruct()
{
	if (Inventory)
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &UHotbarWidget::HandleInventoryChanged);
		Inventory->OnSelectedSlotChanged.RemoveDynamic(this, &UHotbarWidget::HandleSelectedSlotChanged);
	}

	Super::NativeDestruct();
}

void UHotbarWidget::ResolveInventory()
{
	if (const APawn* OwnerPawn = GetOwningPlayerPawn())
	{
		Inventory = OwnerPawn->FindComponentByClass<UInventoryComponent>();
	}

	if (!Inventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("UHotbarWidget: 未能在 OwningPlayerPawn 上找到 UInventoryComponent。"));
	}
}

void UHotbarWidget::RebuildSlots()
{
	SlotWidgets.Reset();

	if (!SlotContainer)
	{
		return;
	}
	SlotContainer->ClearChildren();

	if (!SlotWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("UHotbarWidget: SlotWidgetClass 未设置，无法创建格子。"));
		return;
	}

	const int32 Count = Inventory ? Inventory->SlotCount : 0;
	for (int32 i = 0; i < Count; ++i)
	{
		UHotbarSlotWidget* SlotWidget = CreateWidget<UHotbarSlotWidget>(this, SlotWidgetClass);
		if (!SlotWidget)
		{
			continue;
		}

		if (UHorizontalBoxSlot* BoxSlot = SlotContainer->AddChildToHorizontalBox(SlotWidget))
		{
			BoxSlot->SetPadding(FMargin(4.0f));
		}
		SlotWidgets.Add(SlotWidget);
	}
}

void UHotbarWidget::RefreshAllSlots()
{
	if (!Inventory)
	{
		return;
	}

	for (int32 i = 0; i < SlotWidgets.Num(); ++i)
	{
		if (!SlotWidgets[i])
		{
			continue;
		}
		if (Inventory->Slots.IsValidIndex(i))
		{
			SlotWidgets[i]->SetSlot(Inventory->Slots[i]);
		}
	}
}

void UHotbarWidget::RefreshSelection()
{
	if (!Inventory)
	{
		return;
	}

	for (int32 i = 0; i < SlotWidgets.Num(); ++i)
	{
		if (SlotWidgets[i])
		{
			SlotWidgets[i]->SetSelected(i == Inventory->SelectedSlotIndex);
		}
	}
}

void UHotbarWidget::HandleInventoryChanged()
{
	RefreshAllSlots();
	RefreshSelection();
}

void UHotbarWidget::HandleSelectedSlotChanged(int32 /*NewIndex*/)
{
	RefreshSelection();
}
