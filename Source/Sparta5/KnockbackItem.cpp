// Fill out your copyright notice in the Description page of Project Settings.


#include "KnockbackItem.h"
#include "SpartaCharacter.h"

AKnockbackItem::AKnockbackItem()
{
	BackwardLaunchPower = 900.f;
	UpwardLaunchPower = 1000.f;
	ItemType = "Knockback";
}

void AKnockbackItem::ActivateItem(AActor* Activator)
{
	Super::ActivateItem(Activator);

	if (ASpartaCharacter* PlayerCharacter = Cast<ASpartaCharacter>(Activator))
	{
		const FRotator ControlRotation = PlayerCharacter->GetControlRotation();
		const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);
		const FVector BackwardDirection = -FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector LaunchVelocity = BackwardDirection * BackwardLaunchPower + FVector::UpVector * UpwardLaunchPower;

		PlayerCharacter->LaunchCharacter(LaunchVelocity, true, true);
		DestroyItem();
	}
}
