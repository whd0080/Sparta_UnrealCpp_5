// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeedleActor.generated.h"

class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class SPARTA5_API ANeedleActor : public AActor
{
	GENERATED_BODY()

public:
	ANeedleActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	USceneComponent* Scene;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	UStaticMeshComponent* NeedleMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	UBoxComponent* DamageCollider;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float DamageAmount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float DamageDotThreshold;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnNeedleOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	bool IsOnDamageSide(const AActor* OtherActor) const;
};
