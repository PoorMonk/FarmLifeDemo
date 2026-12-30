#include "FarmLifeDemoCharacter.h"

#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Commands/InputChord.h"
#include "InputActionValue.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

#include "Interaction/InteractionComponent.h"
#include "Plot/FarmActionComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventorySlot.h"
#include "Items/ItemDataAsset.h"
#include "Items/ToolItemDataAsset.h"
#include "Crop/CropDataAsset.h"
#include "UI/HotbarWidget.h"
#include "UI/SleepPromptWidget.h"
#include "Interaction/SleepBedActor.h"
#include "Interaction/Interactable.h"
#include "Time/TimeSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "EngineUtils.h"


DEFINE_LOG_CATEGORY(LogFarmLifeDemoCharacter);

// =========================================================================
// 构造
// =========================================================================
AFarmLifeDemoCharacter::AFarmLifeDemoCharacter()
{
	PrimaryActorTick.bCanEverTick = false;  // Segment 3 起不再需要 Tick(临时 Debug HUD 已移除)

	// Capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// 旋转跟相机走
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	// Camera
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	// Frame the action over the left shoulder so the farmer doesn't hide young crops.
	CameraBoom->SocketOffset = FVector(0, -170, 0);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// 交互组件
	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComponent"));
	FarmActions = CreateDefaultSubobject<UFarmActionComponent>(TEXT("FarmActions"));

	// 工具持握
	ToolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolMesh"));
	ToolMesh->SetupAttachment(GetMesh(), TEXT("hand_r_weapon_socket"));
	ToolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ToolMesh->SetGenerateOverlapEvents(false);
	ToolMesh->SetVisibility(false);

	// 背包
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	Inventory->OnInventoryChanged.AddDynamic(this, &AFarmLifeDemoCharacter::HandleInventoryChanged);
	Inventory->OnSelectedSlotChanged.AddDynamic(this, &AFarmLifeDemoCharacter::HandleSelectedSlotChanged);
}

void AFarmLifeDemoCharacter::BeginPlay()
{
#if WITH_EDITOR
	// Live Coding can leave the Blueprint pointing at a reinstancing archetype.
	// Restore the component that drives the preview before inventory callbacks run.
	if (!IsValid(FarmActions) || FarmActions->GetOwner() != this)
	{
		UE_LOG(LogFarmLifeDemoCharacter, Display, TEXT("Restoring %s.FarmActions after stale reference to %s"),
			*GetPathName(), *GetPathNameSafe(FarmActions.Get()));
		FarmActions = FindComponentByClass<UFarmActionComponent>();
		checkf(FarmActions, TEXT("%s is missing its native FarmActions component"), *GetPathName());
	}
#endif
	Super::BeginPlay();

	// 创建并挂载热栏 UI(仅本地玩家)
	if (IsLocallyControlled() && HotbarWidgetClass)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			HotbarWidget = CreateWidget<UHotbarWidget>(PC, HotbarWidgetClass);
			if (HotbarWidget)
			{
				HotbarWidget->AddToViewport();
			}
		}
	}

	SpawnSleepBedIfNeeded();
	if (IsLocallyControlled() && Controller && FMath::IsNearlyZero(Controller->GetControlRotation().Pitch))
	{
		FRotator View = Controller->GetControlRotation();
		View.Pitch = -55;
		Controller->SetControlRotation(View);
	}
	// Inventory::BeginPlay 会广播初始状态,触发 HandleSelectedSlotChanged → UpdateToolMesh
}

void AFarmLifeDemoCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

// =========================================================================
// Enhanced Input 绑定
// =========================================================================
void AFarmLifeDemoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// 模板
		EIC->BindAction(JumpAction, ETriggerEvent::Started,   this, &ACharacter::Jump);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::Move);
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::Look);

		// 交互 + 时间 Debug
		if (IA_Interact)
		{
			EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &AFarmLifeDemoCharacter::OnInteract);
			EIC->BindAction(IA_Interact, ETriggerEvent::Completed, this, &AFarmLifeDemoCharacter::ReleaseInteract);
			EIC->BindAction(IA_Interact, ETriggerEvent::Canceled, this, &AFarmLifeDemoCharacter::ReleaseInteract);
		}
		if (IA_DebugAdvanceDay) EIC->BindAction(IA_DebugAdvanceDay, ETriggerEvent::Started, this, &AFarmLifeDemoCharacter::OnDebugAdvanceDay);

		PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &AFarmLifeDemoCharacter::OnScrollHotbar);
		PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &AFarmLifeDemoCharacter::OnScrollHotbar);
		PlayerInputComponent->BindKey(FInputChord(EKeys::MouseScrollUp, EModifierKey::Control),
			IE_Pressed, this, &AFarmLifeDemoCharacter::ZoomIn);
		PlayerInputComponent->BindKey(FInputChord(EKeys::MouseScrollDown, EModifierKey::Control),
			IE_Pressed, this, &AFarmLifeDemoCharacter::ZoomOut);

		const UInputAction* SlotActions[] = {
			IA_SelectSlot1, IA_SelectSlot2, IA_SelectSlot3, IA_SelectSlot4, IA_SelectSlot5,
			IA_SelectSlot6, IA_SelectSlot7, IA_SelectSlot8, IA_SelectSlot9, IA_SelectSlot10
		};
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(SlotActions); ++Index)
		{
			if (SlotActions[Index])
			{
				EIC->BindAction(SlotActions[Index], ETriggerEvent::Started, this, &AFarmLifeDemoCharacter::OnSelectSlot, Index);
			}
		}
		if (IA_ClearSlot)
		{
			EIC->BindAction(IA_ClearSlot, ETriggerEvent::Started, this, &AFarmLifeDemoCharacter::OnSelectSlot, int32(INDEX_NONE));
		}
	}
	else
	{
		UE_LOG(LogFarmLifeDemoCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component!"), *GetNameSafe(this));
	}
}

// =========================================================================
// 移动 / 视角(模板)
// =========================================================================
void AFarmLifeDemoCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	if (FarmActions->IsHolding())
	{
		if (FarmActions->IsWorking()) return;
		MovementVector *= .19;
	}
	if (Controller == nullptr) return;

	const FRotator Rotation = Controller->GetControlRotation();
	const FRotator YawRotation(0, Rotation.Yaw, 0);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection   = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, MovementVector.Y);
	AddMovementInput(RightDirection,   MovementVector.X);
}

void AFarmLifeDemoCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (Controller == nullptr) return;

	AddControllerYawInput(LookAxisVector.X);
	AddControllerPitchInput(LookAxisVector.Y);
}

// =========================================================================
// 交互(E)
// =========================================================================
void AFarmLifeDemoCharacter::OnInteract(const FInputActionValue& /*Value*/)
{
	if (SleepPrompt || !InteractionComponent->bInteractionEnabled || FarmActions->Press()) return;
	if (InteractionComponent->HasInteractTarget())
	{
		InteractionComponent->TryInteract();
		return;
	}
	// The dynamically spawned bed may not be in the overlap timer's first result yet.
	ASleepBedActor* Closest = nullptr;
	double Range = 350.0;
	for (TActorIterator<ASleepBedActor> It(GetWorld()); It; ++It)
	{
		const FVector Delta = It->GetActorLocation() - GetActorLocation();
		if (Delta.Size2D() <= Range && GetActorForwardVector().Dot(Delta.GetSafeNormal2D()) >= -.35)
		{
			Closest = *It;
			Range = Delta.Size2D();
		}
	}
	if (Closest) IInteractable::Execute_Interact(Closest, this);
}

void AFarmLifeDemoCharacter::ReleaseInteract(const FInputActionValue&)
{
	FarmActions->Release();
}

void AFarmLifeDemoCharacter::ZoomIn()
{
	if (!SleepPrompt) CameraBoom->TargetArmLength = FMath::Max(260.f, CameraBoom->TargetArmLength - 50.f);
}

void AFarmLifeDemoCharacter::ZoomOut()
{
	if (!SleepPrompt) CameraBoom->TargetArmLength = FMath::Min(760.f, CameraBoom->TargetArmLength + 50.f);
}

void AFarmLifeDemoCharacter::OnToolHitNotify()
{
	FarmActions->Hit();
}

void AFarmLifeDemoCharacter::OpenSleepPrompt()
{
	if (SleepPrompt)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	SleepPrompt = CreateWidget<USleepPromptWidget>(PC, USleepPromptWidget::StaticClass());
	if (!SleepPrompt)
	{
		return;
	}

	FarmActions->Cancel();
	SleepPrompt->OnConfirmed.AddDynamic(this, &AFarmLifeDemoCharacter::ConfirmSleep);
	SleepPrompt->OnCanceled.AddDynamic(this, &AFarmLifeDemoCharacter::CancelSleep);
	SleepPrompt->AddToViewport(100);

	if (InteractionComponent)
	{
		InteractionComponent->SetInteractionEnabled(false);
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(SleepPrompt->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;
	SleepPrompt->SetKeyboardFocus();
}

void AFarmLifeDemoCharacter::ConfirmSleep()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTimeSubsystem* Time = GI->GetSubsystem<UTimeSubsystem>())
		{
			Time->AdvanceDay();
		}
	}

	CancelSleep();
}

void AFarmLifeDemoCharacter::CancelSleep()
{
	if (SleepPrompt)
	{
		SleepPrompt->OnConfirmed.RemoveDynamic(this, &AFarmLifeDemoCharacter::ConfirmSleep);
		SleepPrompt->OnCanceled.RemoveDynamic(this, &AFarmLifeDemoCharacter::CancelSleep);
		SleepPrompt->RemoveFromParent();
		SleepPrompt = nullptr;
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	if (InteractionComponent)
	{
		InteractionComponent->SetInteractionEnabled(true);
	}
}

void AFarmLifeDemoCharacter::SpawnSleepBedIfNeeded()
{
	if (!GetWorld())
	{
		return;
	}

	for (TActorIterator<ASleepBedActor> It(GetWorld()); It; ++It)
	{
		return;
	}

	const float CapsuleHalfHeight = GetCapsuleComponent()
		? GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		: 96.0f;
	const FVector BedLocation = GetActorLocation()
		+ GetActorForwardVector() * 260.0f
		+ FVector(0.0f, 0.0f, -CapsuleHalfHeight + 17.5f);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	GetWorld()->SpawnActor<ASleepBedActor>(ASleepBedActor::StaticClass(), BedLocation, FRotator::ZeroRotator, SpawnParameters);
}

// =========================================================================
// 时间 Debug(])
// =========================================================================
void AFarmLifeDemoCharacter::OnDebugAdvanceDay(const FInputActionValue& /*Value*/)
{
	if (SleepPrompt) return;
	FarmActions->Cancel();
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTimeSubsystem* Time = GI->GetSubsystem<UTimeSubsystem>())
		{
			Time->AdvanceDay();
		}
	}
}

// =========================================================================
// 工具视觉
// =========================================================================
void AFarmLifeDemoCharacter::UpdateToolMesh()
{
	if (!ToolMesh) return;

	UItemDataAsset* Item = Inventory ? Inventory->GetSelectedItem() : nullptr;
	UToolItemDataAsset* Tool = Cast<UToolItemDataAsset>(Item);

	if (Tool && Tool->HeldMesh && !FarmActions->IsHarvesting())
	{
		ToolMesh->SetStaticMesh(Tool->HeldMesh);
		ToolMesh->SetRelativeTransform(Tool->HeldOffset);
		ToolMesh->SetVisibility(true);
	}
	else
	{
		ToolMesh->SetStaticMesh(nullptr);
		ToolMesh->SetVisibility(false);
	}
}

UAnimMontage* AFarmLifeDemoCharacter::GetToolUseMontage() const
{
	const UItemDataAsset* Item = Inventory ? Inventory->GetSelectedItem() : nullptr;
	if (const auto* Tool = Cast<UToolItemDataAsset>(Item)) return Tool->UseMontage;
	if (const auto* Crop = Cast<UCropDataAsset>(Item)) return Crop->UseMontage;
	return nullptr;
}

bool AFarmLifeDemoCharacter::PlayToolUseMontage()
{
	UAnimMontage* Montage = GetToolUseMontage();
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	return Anim && Montage && Anim->Montage_Play(Montage) > 0.f;
}

// =========================================================================
// 背包槽位输入
// =========================================================================
void AFarmLifeDemoCharacter::OnScrollHotbar(FKey Key)
{
	if (SleepPrompt || !Inventory) return;
	Inventory->CycleSlot(Key == EKeys::MouseScrollDown);
}

void AFarmLifeDemoCharacter::OnSelectSlot(int32 SlotIndex)
{
	if (!SleepPrompt && Inventory) Inventory->SelectSlot(SlotIndex);
}

void AFarmLifeDemoCharacter::HandleInventoryChanged()
{
	UpdateToolMesh();
}

void AFarmLifeDemoCharacter::HandleSelectedSlotChanged(int32 /*NewIndex*/)
{
	FarmActions->Cancel();
	UpdateToolMesh();
}

// =========================================================================
// IToolHolder
// =========================================================================
UItemDataAsset* AFarmLifeDemoCharacter::GetCurrentItem_Implementation() const
{
	return Inventory ? Inventory->GetSelectedItem() : nullptr;
}

bool AFarmLifeDemoCharacter::ConsumeCurrentItem_Implementation(int32 Count)
{
	if (!Inventory) return false;
	return Inventory->RemoveFromSlot(Inventory->SelectedSlotIndex, Count);
}

int32 AFarmLifeDemoCharacter::AwardItem_Implementation(UItemDataAsset* Item, int32 Count)
{
	if (!Inventory) return 0;
	return Inventory->AddItem(Item, Count);
}
