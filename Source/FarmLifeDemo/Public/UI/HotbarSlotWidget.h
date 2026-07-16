#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HotbarSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UBorder;
struct FInventorySlot;

/**
 * 单个热栏格子。由 UHotbarWidget 动态创建并填充。
 * WBP 派生类中必须存在同名同类型控件:
 *   - Icon           (Image)
 *   - CountText      (TextBlock)
 *   - SelectionBorder(Border)
 */
UCLASS()
class FARMLIFEDEMO_API UHotbarSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 用槽数据刷新图标 + 数量。空槽则隐藏图标与数字。 */
	void SetSlot(const FInventorySlot& InventorySlot);

	/** 切换选中高亮(改 SelectionBorder 的刷色)。 */
	void SetSelected(bool bSelected);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> SelectionBorder;

	/** 选中时的边框颜色。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hotbar")
	FLinearColor SelectedColor = FLinearColor(1.0f, 0.85f, 0.1f, 1.0f);

	/** 未选中时的边框颜色(默认半透明，几乎不可见)。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hotbar")
	FLinearColor NormalColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.25f);
};
