
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SpartaCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class AController;
struct FInputActionValue;
class UWidgetComponent;
class UUserWidget;


UCLASS()
class SPARTA5_API ASpartaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASpartaCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	class USpringArmComponent* SpringArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	class UCameraComponent* Camera;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="UI")
	UWidgetComponent* OverHeadWidget;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="UI")
	UWidgetComponent* OverHeadDebuffWidget;
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealth() const { return MaxHealth; }
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	UFUNCTION(BlueprintPure, Category = "Debuff")
	int32 GetSlowDebuffStackCount() const { return SlowDebuffStackCount; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	void AddHealth(float AmountHealth);

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void ApplySlowDebuff(float SlowAmount, float Duration);

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void RestoreMoveSpeed();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		AController* EventInstigator,
		AActor* DamageCauser);
	
	void Move(const FInputActionValue& Value);
	void StartJump(const FInputActionValue& Value);
	void StopJump(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint(const FInputActionValue& Value);
	void StopSprint(const FInputActionValue& Value);
	void OnDeath();
	void UpdateOverHeadHP();
	void UpdateOverHeadDebuff();
	void SetOverHeadWidgetVisibility(UUserWidget* WidgetInstance, FName WidgetName, bool bVisible) const;
	void UpdateMoveSpeed();
	void RemoveSlowDebuff(float SlowAmount);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float Health;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Debuff")
	FName SlowDebuffImageWidgetName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|Debuff")
	FName SlowDebuffStackTextWidgetName;

private:
	float NormalSpeed;
	float SprintSpeedMultiplier;
	float SprintSpeed;
	float CurrentSlowAmount;
	int32 SlowDebuffStackCount;
	bool bIsSprinting;
	TArray<FTimerHandle> SlowDebuffTimerHandles;
};
