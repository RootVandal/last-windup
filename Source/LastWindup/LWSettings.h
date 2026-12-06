#pragma once

#include "CoreMinimal.h"

namespace LWSettings
{
	void Load();
	void Save();
	float GetSound();
	float GetMusic();
	void SetSound(float Value);
	void SetMusic(float Value);

	inline bool bInvincible = false;
}
