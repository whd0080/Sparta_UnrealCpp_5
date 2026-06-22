
#include "SlowingItem.h"
#include "SpartaCharacter.h"

ASlowingItem::ASlowingItem()
{
	SlowAmount = 100.f;
	SlowDuration = 10.f;
	ItemType = "Slowing";
}

void ASlowingItem::ActivateItem(AActor* Activator)
{
	Super::ActivateItem(Activator);

	if (ASpartaCharacter* PlayerCharacter = Cast<ASpartaCharacter>(Activator))
	{
		PlayerCharacter->ApplySlowDebuff(SlowAmount, SlowDuration);
		DestroyItem();
	}
}
