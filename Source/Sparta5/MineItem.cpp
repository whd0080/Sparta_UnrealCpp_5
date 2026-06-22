
#include "MineItem.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"

AMineItem::AMineItem()
{
	AutoExplosionDelay = 10.f;
	ExplosionDelay = 1.f;
	ExplosionRadius = 500.f;
	ExplosionDamage = 35;
	ItemType = "Mine";

	ExplosionCollision = CreateDefaultSubobject<USphereComponent>(TEXT("ExplosionCollision"));
	ExplosionCollision->InitSphereRadius(ExplosionRadius);
	ExplosionCollision->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	ExplosionCollision->SetupAttachment(Scene);
}

void AMineItem::ActivateItem(AActor* Activator)
{
	if (PickupSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(
			GetWorld(),
			PickupSound,
			GetActorLocation(),
			FRotator::ZeroRotator,
			GetMasterVolume()
			);
	}
	
	GetWorld()->GetTimerManager().SetTimer(
		ExplosionTimerHandle,
		this,
		&AMineItem::Explode,
		ExplosionDelay,
		false
		);
}

void AMineItem::Explode()
{
	TArray<AActor*> OverlappingActors;
	ExplosionCollision->GetOverlappingActors(OverlappingActors);
	for (AActor* Actor : OverlappingActors)
	{
		if (Actor && Actor->ActorHasTag("Player"))
		{
			UGameplayStatics::ApplyDamage(
				Actor,
				ExplosionDamage,
				nullptr,
				this,
				UDamageType::StaticClass()
				);
		}
	}

	if (PickupParticle)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			GetWorld(),
			PickupParticle,
			GetActorLocation(),
			GetActorRotation(),
			FVector(2.5f, 2.5f, 2.5f),
			true
			);
	}

	if (ExplodeSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(
			GetWorld(),
			ExplodeSound,
			GetActorLocation(),
			FRotator::ZeroRotator,
			GetMasterVolume()
			);
	}
	DestroyItem();
}

void AMineItem::BeginPlay()
{
	Super::BeginPlay();

	GetWorldTimerManager().SetTimer(
		AutoExplodeTimerHandle,
		this,
		&AMineItem::Explode,
		AutoExplosionDelay,
		false
		);
}
