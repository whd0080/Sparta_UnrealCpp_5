
#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "MovingActor.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UBoxComponent;
class UChildActorComponent;

UCLASS()
class SPARTA5_API AMovingActor : public AActor
{
	GENERATED_BODY()
	
public:
	AMovingActor();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scene")
	USceneComponent* Scene;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mesh")
	UStaticMeshComponent* SM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mesh")
	UBoxComponent* BoxColider;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bIsMoving = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FVector MoveDirection = FVector(1.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MoveSpeed = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bIsLoop = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (EditCondition = "bIsLoop", ClampMin = "0.0"))
	float MoveDistance = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotation")
	bool bIsRotating = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotation")
	FVector RotationDirection = FVector(0.f, 0.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rotation")
	float RotationSpeed = 90.f;

protected:
	virtual void BeginPlay() override;

	void Movement(float DeltaTime);
	void Rotation(float DeltaTime);

public:	
	virtual void Tick(float DeltaTime) override;

private:
	float CurrentMoveDistance;
	float MoveDirectionSign;
	float RemainDistance = 0.f;
	bool bIsReversed = false;
};
