
#include "SpartaGameInstance.h"

USpartaGameInstance::USpartaGameInstance()
{
	TotalScore = 0;
	CurrentLevelIndex = 0;
	MasterVolume = 0.5f;
}

void USpartaGameInstance::AddToScore(int32 Amount)
{
	TotalScore += Amount;
	
}

void USpartaGameInstance::SetMasterVolume(float Volume)
{
	MasterVolume = FMath::Clamp(Volume, 0.f, 1.f);
}

float USpartaGameInstance::GetMasterVolume() const
{
	return MasterVolume;
}
