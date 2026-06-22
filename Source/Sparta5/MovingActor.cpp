
#include "MovingActor.h"

#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/StaticMeshComponent.h"

AMovingActor::AMovingActor()
{
	PrimaryActorTick.bCanEverTick = true;

	BoxColider = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollider"));
	SetRootComponent(BoxColider);
	
	SM = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SM"));
	SM->SetupAttachment(RootComponent);
	SM->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Scene = CreateDefaultSubobject<USceneComponent>(TEXT("Scene"));
	Scene->SetupAttachment(BoxColider);

	bIsMoving = true;
	MoveDirection = FVector(1.f, 0.f, 0.f);
	MoveSpeed = 400.f;
	bIsLoop = true;
	MoveDistance = 500.f;

	bIsRotating = false;
	RotationDirection = FVector(0.f, 0.f, 1.f);
	RotationSpeed = 90.f;

	CurrentMoveDistance = 0.f;
	MoveDirectionSign = 1.f;
}

void AMovingActor::BeginPlay()
{
	Super::BeginPlay();

	if (MoveDirection.IsNearlyZero())
	{
		MoveDirection = FVector(1.f, 0.f, 0.f);
	}

	if (RotationDirection.IsNearlyZero())
	{
		RotationDirection = FVector(0.f, 0.f, 1.f);
	}
}

void AMovingActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsMoving) Movement(DeltaTime);
	if (bIsRotating) Rotation(DeltaTime);
}

void AMovingActor::Movement(float DeltaTime)
{
	if (!bIsMoving || MoveSpeed <= 0.f)
	{
		return;
	}
	
	FVector Direction = MoveDirection.GetSafeNormal();

	if (bIsLoop && bIsReversed)
	{
		Direction = -Direction;
	}
		
	if (Direction.IsNearlyZero())
	{
		return;
	}

	FVector StartLocation = GetActorLocation();

	if (MoveDistance > RemainDistance)
	{
		AddActorLocalOffset(Direction * MoveSpeed * DeltaTime);
	}

	FVector CurrentLocation = GetActorLocation();

	RemainDistance += FVector::Dist(StartLocation, CurrentLocation);

	if (RemainDistance >= MoveDistance)
	{
		if (bIsLoop)
		{
			bIsReversed = !bIsReversed;
			RemainDistance = 0.f;
		}
		else
		{
			bIsMoving = false;
		}
	}
}

void AMovingActor::Rotation(float DeltaTime)
{
	if (RotationSpeed <= 0.f)
	{
		return;
	}

	const FVector Direction = RotationDirection.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		return;
	}

	const FRotator DeltaRotation(
		Direction.Y * RotationSpeed * DeltaTime,
		Direction.Z * RotationSpeed * DeltaTime,
		Direction.X * RotationSpeed * DeltaTime
	);

	AddActorLocalRotation(DeltaRotation);
}
