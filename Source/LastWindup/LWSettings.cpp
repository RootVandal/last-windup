#include "LWSettings.h"

#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* Section = TEXT("LastWindup");
	float GSound = 1.f;
	float GMusic = 0.8f;
	bool GLoaded = false;
}

void LWSettings::Load()
{
	if (GLoaded || !GConfig)
	{
		return;
	}
	GLoaded = true;
	GConfig->GetFloat(Section, TEXT("Sound"), GSound, GGameUserSettingsIni);
	GConfig->GetFloat(Section, TEXT("Music"), GMusic, GGameUserSettingsIni);
	GSound = FMath::Clamp(GSound, 0.f, 1.f);
	GMusic = FMath::Clamp(GMusic, 0.f, 1.f);
}

void LWSettings::Save()
{
	if (!GConfig)
	{
		return;
	}
	GConfig->SetFloat(Section, TEXT("Sound"), GSound, GGameUserSettingsIni);
	GConfig->SetFloat(Section, TEXT("Music"), GMusic, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

float LWSettings::GetSound()
{
	return GSound;
}

float LWSettings::GetMusic()
{
	return GMusic;
}

void LWSettings::SetSound(float Value)
{
	GSound = FMath::Clamp(Value, 0.f, 1.f);
}

void LWSettings::SetMusic(float Value)
{
	GMusic = FMath::Clamp(Value, 0.f, 1.f);
}
