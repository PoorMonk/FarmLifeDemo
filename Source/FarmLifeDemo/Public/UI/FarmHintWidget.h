#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FarmHintWidget.generated.h"

class UTextBlock;

UCLASS()
class UFarmHintWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void ShowHint(const FString& Message, FLinearColor Tint);
protected:
	virtual void NativeOnInitialized() override;
private:
	FString LastMessage;
	FLinearColor LastTint = FLinearColor::White;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Caption;
};
