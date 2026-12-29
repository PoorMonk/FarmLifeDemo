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
#include "InputActionValue.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

#include "Interaction/InteractionComponent.h"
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
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// 交互组件
	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComponent"));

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
		if (IA_Interact)        EIC->BindAction(IA_Interact,        ETriggerEvent::Started, this, &AFarmLifeDemoCharacter::OnInteract);
		if (IA_DebugAdvanceDay) EIC->BindAction(IA_DebugAdvanceDay, ETriggerEvent::Started, this, &AFarmLifeDemoCharacter::OnDebugAdvanceDay);

		// 背包槽位 1-9 + 清空
		if (IA_SelectSlot1) EIC->BindAction(IA_SelectSlot1, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot1);
		if (IA_SelectSlot2) EIC->BindAction(IA_SelectSlot2, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot2);
		if (IA_SelectSlot3) EIC->BindAction(IA_SelectSlot3, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot3);
		if (IA_SelectSlot4) EIC->BindAction(IA_SelectSlot4, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot4);
		if (IA_SelectSlot5) EIC->BindAction(IA_SelectSlot5, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot5);
		if (IA_SelectSlot6) EIC->BindAction(IA_SelectSlot6, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot6);
		if (IA_SelectSlot7) EIC->BindAction(IA_SelectSlot7, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot7);
		if (IA_SelectSlot8) EIC->BindAction(IA_SelectSlot8, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot8);
		if (IA_SelectSlot9) EIC->BindAction(IA_SelectSlot9, ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnSelectSlot9);
		if (IA_ClearSlot)   EIC->BindAction(IA_ClearSlot,   ETriggerEvent::Triggered, this, &AFarmLifeDemoCharacter::OnClearSlot);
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
	const FVector2D MovementVector = Value.Get<FVector2D>();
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
	// Sleeping is a direct interaction; do not play the currently held tool montage first.
	if (InteractionComponent && Cast<ASleepBedActor>(InteractionComponent->CurrentInteractableActor))
	{
		InteractionComponent->TryInteract();
		return;
	}

	// Fallback for the dynamically spawned bed: if overlap scoring has not selected it
	// yet, a nearby bed can still be interacted with immediately.
	ASleepBedActor* NearbyBed = nullptr;
	float BestBedDistance = TNumericLimits<float>::Max();
	for (TActorIterator<ASleepBedActor> It(GetWorld()); It; ++It)
	{
		ASleepBedActor* Bed = *It;
		if (!IsValid(Bed))
		{
			continue;
		}

		const FVector ToBed = Bed->GetActorLocation() - GetActorLocation();
		const float Distance = ToBed.Size2D();
		const float ForwardDot = FVector::DotProduct(
			GetActorForwardVector().GetSafeNormal2D(),
			ToBed.GetSafeNormal2D());
		if (Distance <= 350.0f && ForwardDot >= -0.35f && Distance < BestBedDistance)
		{
			NearbyBed = Bed;
			BestBedDistance = Distance;
		}
	}

	if (NearbyBed)
	{
		IInteractable::Execute_Interact(NearbyBed, this);
		return;
	}

	// 有 Montage 就播放,等 AnimNotify_ToolHit 在峰值帧触发 TryInteract;
	// 没 Montage(空手 / 产物 / Misc / 工具未配)直接交互。
	if (!PlayToolUseMontage())
	{
		if (InteractionComponent)
		{
			InteractionComponent->TryInteract();
		}
	}
}

void AFarmLifeDemoCharacter::OnToolHitNotify()
{
	if (InteractionComponent)
	{
		InteractionComponent->TryInteract();
	}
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

	if (Tool && Tool->HeldMesh)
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

bool AFarmLifeDemoCharacter::PlayToolUseMontage()
{
	UItemDataAsset* Item = Inventory ? Inventory->GetSelectedItem() : nullptr;
	if (!Item) return false;

	UAnimMontage* Montage = nullptr;
	if (UToolItemDataAsset* Tool = Cast<UToolItemDataAsset>(Item))
	{
		Montage = Tool->UseMontage;
	}
	else if (UCropDataAsset* Crop = Cast<UCropDataAsset>(Item))
	{
		Montage = Crop->UseMontage;
	}

	if (!Montage) return false;

	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance) return false;

	AnimInstance->Montage_Play(Montage);
	return true;
}

// =========================================================================
// 背包槽位输入
// =========================================================================
void AFarmLifeDemoCharacter::OnSelectSlot1(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(0); }
void AFarmLifeDemoCharacter::OnSelectSlot2(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(1); }
void AFarmLifeDemoCharacter::OnSelectSlot3(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(2); }
void AFarmLifeDemoCharacter::OnSelectSlot4(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(3); }
void AFarmLifeDemoCharacter::OnSelectSlot5(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(4); }
void AFarmLifeDemoCharacter::OnSelectSlot6(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(5); }
void AFarmLifeDemoCharacter::OnSelectSlot7(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(6); }
void AFarmLifeDemoCharacter::OnSelectSlot8(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(7); }
void AFarmLifeDemoCharacter::OnSelectSlot9(const FInputActionValue&) { if (Inventory) Inventory->SelectSlot(8); }
void AFarmLifeDemoCharacter::OnClearSlot(const FInputActionValue&)    { if (Inventory) Inventory->SelectSlot(INDEX_NONE); }

void AFarmLifeDemoCharacter::HandleInventoryChanged()
{
	UpdateToolMesh();
}

void AFarmLifeDemoCharacter::HandleSelectedSlotChanged(int32 /*NewIndex*/)
{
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
