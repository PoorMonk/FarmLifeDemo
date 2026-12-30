#include "Inventory/InventoryComponent.h"
#include "Items/ItemDataAsset.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	Slots.SetNum(SlotCount);
	for (FInventorySlot& Slot : Slots)
	{
		Slot.Clear();
	}

	InitFromDefaultLoadout();

	// 广播一次让 UMG 拿到初始状态(Character 已经在构造里 AddDynamic 绑好)
	OnInventoryChanged.Broadcast();
	OnSelectedSlotChanged.Broadcast(SelectedSlotIndex);
}

void UInventoryComponent::InitFromDefaultLoadout()
{
	for (const FDefaultLoadoutEntry& Entry : DefaultLoadout)
	{
		if (!Entry.Item || Entry.Count <= 0) continue;
		if (!Slots.IsValidIndex(Entry.SlotIndex)) continue;

		Slots[Entry.SlotIndex].Item = Entry.Item;
		Slots[Entry.SlotIndex].Count = FMath::Min(Entry.Count, Entry.Item->MaxStackSize);
	}
}

int32 UInventoryComponent::AddItem(UItemDataAsset* Item, int32 Count)
{
	if (!Item || Count <= 0) return 0;

	int32 Remaining = Count;
	const int32 MaxStack = FMath::Max(1, Item->MaxStackSize);

	// 1) 同物品已有槽优先填充(可堆叠时)
	if (Item->bStackable)
	{
		for (FInventorySlot& Slot : Slots)
		{
			if (Remaining <= 0) break;
			if (Slot.Item == Item && Slot.Count < MaxStack)
			{
				const int32 Space = MaxStack - Slot.Count;
				const int32 Add = FMath::Min(Space, Remaining);
				Slot.Count += Add;
				Remaining -= Add;
			}
		}
	}

	// 2) 空槽填新栈
	for (FInventorySlot& Slot : Slots)
	{
		if (Remaining <= 0) break;
		if (Slot.IsEmpty())
		{
			const int32 Add = Item->bStackable ? FMath::Min(MaxStack, Remaining) : 1;
			Slot.Item = Item;
			Slot.Count = Add;
			Remaining -= Add;
		}
	}

	const int32 Added = Count - Remaining;
	if (Added > 0)
	{
		OnInventoryChanged.Broadcast();
	}
	return Added;
}

bool UInventoryComponent::RemoveFromSlot(int32 SlotIndex, int32 Count)
{
	if (!Slots.IsValidIndex(SlotIndex)) return false;
	FInventorySlot& Slot = Slots[SlotIndex];
	if (Slot.IsEmpty() || Count <= 0 || Slot.Count < Count) return false;

	Slot.Count -= Count;
	if (Slot.Count <= 0)
	{
		Slot.Clear();
	}

	OnInventoryChanged.Broadcast();
	return true;
}

void UInventoryComponent::SelectSlot(int32 NewIndex)
{
	const int32 Clamped = Slots.IsValidIndex(NewIndex) ? NewIndex : INDEX_NONE;
	if (Clamped == SelectedSlotIndex) return;

	SelectedSlotIndex = Clamped;
	OnSelectedSlotChanged.Broadcast(SelectedSlotIndex);
}

void UInventoryComponent::CycleSlot(bool bForward)
{
	const int32 NumSlots = Slots.Num();
	const int32 Step = bForward ? 1 : -1;
	int32 Index = Slots.IsValidIndex(SelectedSlotIndex) ? SelectedSlotIndex : (bForward ? -1 : NumSlots);
	for (int32 Checked = 0; Checked < NumSlots; ++Checked)
	{
		Index = (Index + Step + NumSlots) % NumSlots;
		if (!Slots[Index].IsEmpty())
		{
			SelectSlot(Index);
			return;
		}
	}
	SelectSlot(INDEX_NONE);
}

UItemDataAsset* UInventoryComponent::GetSelectedItem() const
{
	if (!Slots.IsValidIndex(SelectedSlotIndex)) return nullptr;
	return Slots[SelectedSlotIndex].Item;
}

int32 UInventoryComponent::GetSelectedCount() const
{
	if (!Slots.IsValidIndex(SelectedSlotIndex)) return 0;
	return Slots[SelectedSlotIndex].Count;
}
