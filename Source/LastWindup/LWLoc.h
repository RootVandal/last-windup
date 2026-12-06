#pragma once

#include "CoreMinimal.h"

namespace LWLoc
{
	void SetLang(int32 Lang);
	int32 GetLang();
	FString Str(const TCHAR* Key);
}
