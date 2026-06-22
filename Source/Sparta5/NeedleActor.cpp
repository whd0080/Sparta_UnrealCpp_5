// Fill out your copyright notice in the Description page of Project Settings.


#include "NeedleActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

ANeedleActor::ANeedleActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Scene = CreateDefaultSubobject<USceneComponent>(TEXT("Scene"));
	SetRootComponent(Scene);

	DamageCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageCollider"));
	DamageCollider->SetupAttachment(Scene);
	DamageCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DamageCollider->SetCollisionObjectType(ECC_WorldDynamic);
	DamageCollider->SetCollisionResponseToAllChannels(ECR_Ignore);
	DamageCollider->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DamageCollider->SetGenerateOverlapEvents(true);

	NeedleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NeedleMesh"));
	NeedleMesh->SetupAttachment(Scene);
	NeedleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	DamageAmount = 20.f;
	DamageDotThreshold = 0.f;
}

void ANeedleActor::BeginPlay()
{
	Super::BeginPlay();

	if (DamageCollider)
	{
		DamageCollider->OnComponentBeginOverlap.AddDynamic(this, &ANeedleActor::OnNeedleOverlap);
	}
}

void ANeedleActor::OnNeedleOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this || !OtherActor->ActorHasTag("Player"))
	{
		return;
	}

	if (!IsOnDamageSide(OtherActor))
	{
		return;
	}

	UGameplayStatics::ApplyDamage(
		OtherActor,
		DamageAmount,
		nullptr,
		this,
		UDamageType::StaticClass());
}

bool ANeedleActor::IsOnDamageSide(const AActor* OtherActor) const
{
	if (!OtherActor)
	{
		return false;
	}

	const FVector DamageDirection = GetActorForwardVector();
	const FVector DirectionToOther = (OtherActor->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	return FVector::DotProduct(DamageDirection, DirectionToOther) >= DamageDotThreshold;
}
