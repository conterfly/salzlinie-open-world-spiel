#include "Graphics/SLGraphicsOption.h"

#include "Engine/Texture2D.h"

FString FSLGraphicsOption::GetPreviewName(FName Option)
{
	return TEXT("T_Preview_") + Option.ToString();
}

TSoftObjectPtr<UTexture2D> FSLGraphicsOption::GetPreview() const
{
	const FString Name = GetPreviewName(Id);
	return TSoftObjectPtr<UTexture2D>(FSoftObjectPath(FString::Printf(TEXT("/Game/SL/Render/030_Grafikeinstellungen/%s.%s"), *Name, *Name)));
}
