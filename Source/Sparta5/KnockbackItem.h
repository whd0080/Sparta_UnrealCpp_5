// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseItem.h"
#include "KnockbackItem.generated.h"

/**
 * 
 */
UCLASS()
class SPARTA5_API AKnockbackItem : public ABaseItem
{
	GENERATED_BODY()

public:
	AKnockbackItem();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	float BackwardLaunchPower;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	float UpwardLaunchPower;

	virtual void ActivateItem(AActor* Activator) override;
	
};
