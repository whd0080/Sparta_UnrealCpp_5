
#include "SpartaCharacter.h"

#include "EnhancedInputcomponent.h"
#include "SpartaGameState.h"
#include "SpartaPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/Widgetcomponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASpartaCharacter::ASpartaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// SpringArm과 Camera를 만들어 3인칭 시점 구조를 구성합니다.
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 600.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	OverHeadWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverHeadWidget"));
	OverHeadWidget->SetupAttachment(GetMesh());
	OverHeadWidget->SetWidgetSpace(EWidgetSpace::Screen);
	OverHeadWidget->SetRelativeLocation(FVector(0.f, 0.f, 200.f));
	OverHeadWidget->SetDrawSize(FVector2D(200.f, 30.f));
	OverHeadWidget->SetDrawAtDesiredSize(false);

	OverHeadDebuffWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverHeadDebuffWidget"));
	OverHeadDebuffWidget->SetupAttachment(GetMesh());
	OverHeadDebuffWidget->SetWidgetSpace(EWidgetSpace::Screen);
	OverHeadDebuffWidget->SetRelativeLocation(FVector(0.f, 0.f, 235.f));
	OverHeadDebuffWidget->SetDrawSize(FVector2D(120.f, 40.f));
	OverHeadDebuffWidget->SetDrawAtDesiredSize(false);
	OverHeadDebuffWidget->SetVisibility(false);
	OverHeadDebuffWidget->SetHiddenInGame(true);

	static ConstructorHelpers::FClassFinder<UUserWidget> SlowDebuffWidgetClass(TEXT("/Game/UI/WBP_SlowDebuff"));
	if (SlowDebuffWidgetClass.Succeeded())
	{
		OverHeadDebuffWidget->SetWidgetClass(SlowDebuffWidgetClass.Class);
	}
	
	// 캐릭터 몸체는 Controller 회전에 직접 따라가지 않게 합니다.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// SpringArm만 Controller 회전을 따라가서 카메라가 자연스럽게 회전합니다.
	SpringArm->bUsePawnControlRotation = true;

	NormalSpeed = 450.f;
	SprintSpeedMultiplier = 2.5f;
	SprintSpeed = NormalSpeed * SprintSpeedMultiplier;
	CurrentSlowAmount = 0.f;
	SlowDebuffStackCount = 0;
	bIsSprinting = false;
	SlowDebuffImageWidgetName = TEXT("DebuffImage");
	SlowDebuffStackTextWidgetName = TEXT("DebuffStack");

	// 이동, 점프, 중력, 회전, 마찰은 CharacterMovement가 처리합니다.
	GetCharacterMovement()->MaxWalkSpeed = NormalSpeed;
	GetCharacterMovement()->JumpZVelocity = 800.f;
	GetCharacterMovement()->GravityScale = 1.3f;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 720.f, 0.f);

	GetCharacterMovement()->BrakingDecelerationWalking = 4096.f;
	GetCharacterMovement()->GroundFriction = 12.f;
	GetCharacterMovement()->BrakingFrictionFactor = 2.f;

	GetCharacterMovement()->bUseSeparateBrakingFriction = true;
	GetCharacterMovement()->BrakingFriction = 12.f;

	// 충돌은 Character의 Capsule이 담당하고, Mesh는 시각용으로만 둡니다.
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MaxHealth = 100.f;
	Health = MaxHealth;
}

void ASpartaCharacter::AddHealth(float AmountHealth)
{
	Health = FMath::Clamp(Health + AmountHealth, 0, MaxHealth);
	UpdateOverHeadHP();
}

void ASpartaCharacter::ApplySlowDebuff(float SlowAmount, float Duration)
{
	const float AppliedSlowAmount = FMath::Max(0.f, SlowAmount);
	CurrentSlowAmount += AppliedSlowAmount;
	SlowDebuffStackCount++;
	UpdateMoveSpeed();
	UpdateOverHeadDebuff();

	if (GetWorld() && Duration > 0.f)
	{
		FTimerHandle SlowDebuffTimerHandle;
		FTimerDelegate TimerDelegate;
		TimerDelegate.BindUObject(this, &ASpartaCharacter::RemoveSlowDebuff, AppliedSlowAmount);

		GetWorldTimerManager().SetTimer(
			SlowDebuffTimerHandle,
			TimerDelegate,
			Duration,
			false);
		SlowDebuffTimerHandles.Add(SlowDebuffTimerHandle);
	}
}

void ASpartaCharacter::RestoreMoveSpeed()
{
	if (GetWorld())
	{
		for (FTimerHandle& SlowDebuffTimerHandle : SlowDebuffTimerHandles)
		{
			GetWorldTimerManager().ClearTimer(SlowDebuffTimerHandle);
		}
	}

	SlowDebuffTimerHandles.Empty();
	CurrentSlowAmount = 0.f;
	SlowDebuffStackCount = 0;
	UpdateMoveSpeed();
	UpdateOverHeadDebuff();
}

void ASpartaCharacter::BeginPlay()
{
	Super::BeginPlay();

	UpdateOverHeadHP();
	UpdateOverHeadDebuff();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->PlayerCameraManager->ViewPitchMin = -20.f;
		PC->PlayerCameraManager->ViewPitchMax = 20.f;
	}
}

void ASpartaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (ASpartaPlayerController* PlayerController = Cast<ASpartaPlayerController>(GetController()))
		{
			EnhancedInput->BindAction(PlayerController->MoveAction,ETriggerEvent::Triggered,this, &ASpartaCharacter::Move);
			EnhancedInput->BindAction(PlayerController->LookAction,ETriggerEvent::Triggered,this, &ASpartaCharacter::Look);
			EnhancedInput->BindAction(PlayerController->JumpAction,ETriggerEvent::Started,this, &ASpartaCharacter::StartJump);
			EnhancedInput->BindAction(PlayerController->JumpAction,ETriggerEvent::Completed,this, &ASpartaCharacter::StopJump);
			EnhancedInput->BindAction(PlayerController->SprintAction,ETriggerEvent::Started,this, &ASpartaCharacter::StartSprint);
			EnhancedInput->BindAction(PlayerController->SprintAction,ETriggerEvent::Completed,this, &ASpartaCharacter::StopSprint);
		}
	}
}

float ASpartaCharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Clamp(Health - ActualDamage, 0.f, MaxHealth);
	UpdateOverHeadHP();

	if (Health <= 0.f)
	{
		OnDeath();
	}

	return ActualDamage;
}

void ASpartaCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller) return;

	const FVector2D MoveInput = Value.Get<FVector2D>();

	if (MoveInput.IsNearlyZero()) return;

	const FRotator ControlRotation = Controller->GetControlRotation();
	const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, MoveInput.X);
	AddMovementInput(RightDirection, MoveInput.Y);
}

void ASpartaCharacter::StartJump(const FInputActionValue& Value)
{
	if (!Controller) return;

	if (Value.Get<bool>()) Jump();
}

void ASpartaCharacter::StopJump(const FInputActionValue& Value)
{
	if (!Controller) return;

	if (Value.Get<bool>()) StopJumping();
}

void ASpartaCharacter::Look(const FInputActionValue& Value)
{
	if (!Controller) return;

	FVector2D LookInput = Value.Get<FVector2D>();
	
	AddControllerYawInput(LookInput.X);
	AddControllerPitchInput(LookInput.Y);
}

void ASpartaCharacter::StartSprint(const FInputActionValue& Value)
{
	if (!Controller) return;

	bIsSprinting = true;
	UpdateMoveSpeed();
}

void ASpartaCharacter::StopSprint(const FInputActionValue& Value)
{
	if (!Controller) return;

	bIsSprinting = false;
	UpdateMoveSpeed();
}

void ASpartaCharacter::OnDeath()
{
	ASpartaGameState* SpartaGameState = GetWorld() ? GetWorld()->GetGameState<ASpartaGameState>() : nullptr;
	if (SpartaGameState)
	{
		SpartaGameState->OnGameOver();
	}
}

void ASpartaCharacter::UpdateOverHeadHP()
{
	if (!OverHeadWidget) return;

	UUserWidget* OverHeadWidgetInstance = OverHeadWidget->GetUserWidgetObject();

	if (!OverHeadWidgetInstance) return;
	
	if (UProgressBar* HPBar = Cast<UProgressBar>(OverHeadWidgetInstance->GetWidgetFromName(TEXT("HPBar"))))
	{
		HPBar->SetPercent(GetHealthPercent());
	}
}

void ASpartaCharacter::UpdateOverHeadDebuff()
{
	const bool bHasSlowDebuff = SlowDebuffStackCount > 0;

	if (OverHeadDebuffWidget)
	{
		OverHeadDebuffWidget->SetVisibility(bHasSlowDebuff, true);
		OverHeadDebuffWidget->SetHiddenInGame(!bHasSlowDebuff);

		if (UUserWidget* DebuffWidgetInstance = OverHeadDebuffWidget->GetUserWidgetObject())
		{
			SetOverHeadWidgetVisibility(DebuffWidgetInstance, SlowDebuffImageWidgetName, bHasSlowDebuff);
			SetOverHeadWidgetVisibility(DebuffWidgetInstance, SlowDebuffStackTextWidgetName, bHasSlowDebuff);

			if (UTextBlock* StackText = Cast<UTextBlock>(DebuffWidgetInstance->GetWidgetFromName(SlowDebuffStackTextWidgetName)))
			{
				StackText->SetText(FText::FromString(FString::Printf(TEXT("x %d"), SlowDebuffStackCount)));
			}
		}
	}

	if (OverHeadWidget)
	{
		if (UUserWidget* OverHeadWidgetInstance = OverHeadWidget->GetUserWidgetObject())
		{
			SetOverHeadWidgetVisibility(OverHeadWidgetInstance, SlowDebuffImageWidgetName, bHasSlowDebuff);
			SetOverHeadWidgetVisibility(OverHeadWidgetInstance, SlowDebuffStackTextWidgetName, bHasSlowDebuff);

			if (UTextBlock* StackText = Cast<UTextBlock>(OverHeadWidgetInstance->GetWidgetFromName(SlowDebuffStackTextWidgetName)))
			{
				StackText->SetText(FText::AsNumber(SlowDebuffStackCount));
			}
		}
	}
}

void ASpartaCharacter::SetOverHeadWidgetVisibility(UUserWidget* WidgetInstance, FName WidgetName, bool bVisible) const
{
	if (!WidgetInstance || WidgetName.IsNone()) return;

	if (UWidget* Widget = WidgetInstance->GetWidgetFromName(WidgetName))
	{
		Widget->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void ASpartaCharacter::UpdateMoveSpeed()
{
	if (!GetCharacterMovement()) return;

	const float BaseSpeed = FMath::Max(0.f, NormalSpeed - CurrentSlowAmount);
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? BaseSpeed * SprintSpeedMultiplier : BaseSpeed;
	SprintSpeed = NormalSpeed * SprintSpeedMultiplier;
}

void ASpartaCharacter::RemoveSlowDebuff(float SlowAmount)
{
	CurrentSlowAmount = FMath::Max(0.f, CurrentSlowAmount - SlowAmount);
	SlowDebuffStackCount = FMath::Max(0, SlowDebuffStackCount - 1);
	UpdateMoveSpeed();
	UpdateOverHeadDebuff();
}
