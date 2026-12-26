#include "SLCameraOptions.h"

#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<bool> CVarMotionBlur(TEXT("sl.Camera.MotionBlur"), true, TEXT("Bewegungsunschaerfe"));
	TAutoConsoleVariable<bool> CVarVignette(TEXT("sl.Camera.Vignette"), true, TEXT("Dunkle Bildraender"));
	TAutoConsoleVariable<bool> CVarRoll(TEXT("sl.Camera.Roll"), true, TEXT("Schraeglage in Kurven"));
	TAutoConsoleVariable<bool> CVarSpeedFov(TEXT("sl.Camera.SpeedFov"), true, TEXT("Breiteres Sichtfeld bei Tempo"));
	TAutoConsoleVariable<bool> CVarSmoothExposure(TEXT("sl.Camera.SmoothExposure"), true, TEXT("Belichtung passt sich langsam an, 0 = sofort"));
	TAutoConsoleVariable<float> CVarShake(TEXT("sl.Camera.Shake"), 1.0f, TEXT("Staerke der Erschuetterung, 0 bis 1"));
	TAutoConsoleVariable<float> CVarMouse(TEXT("sl.Camera.MouseSensitivity"), 1.0f, TEXT("Empfindlichkeit der Maus, 1 = Grundeinstellung"));
	TAutoConsoleVariable<float> CVarStick(TEXT("sl.Camera.StickSensitivity"), 1.0f, TEXT("Empfindlichkeit des Sticks, 1 = Grundeinstellung"));
	TAutoConsoleVariable<bool> CVarInvertY(TEXT("sl.Camera.InvertY"), false, TEXT("Oben und unten beim Umsehen vertauschen"));

	constexpr float MaxSensitivity = 10.0f;
}

bool FSLCameraOptions::IsMotionBlurOn()
{
	return CVarMotionBlur.GetValueOnGameThread();
}

bool FSLCameraOptions::IsVignetteOn()
{
	return CVarVignette.GetValueOnGameThread();
}

bool FSLCameraOptions::IsRollOn()
{
	return CVarRoll.GetValueOnGameThread();
}

bool FSLCameraOptions::IsSpeedFovOn()
{
	return CVarSpeedFov.GetValueOnGameThread();
}

bool FSLCameraOptions::IsExposureSmooth()
{
	return CVarSmoothExposure.GetValueOnGameThread();
}

float FSLCameraOptions::GetShake01()
{
	return FMath::Clamp(CVarShake.GetValueOnGameThread(), 0.0f, 1.0f);
}

float FSLCameraOptions::GetMouseFactor()
{
	return FMath::Clamp(CVarMouse.GetValueOnGameThread(), 0.0f, MaxSensitivity);
}

float FSLCameraOptions::GetStickFactor()
{
	return FMath::Clamp(CVarStick.GetValueOnGameThread(), 0.0f, MaxSensitivity);
}

bool FSLCameraOptions::IsLookInverted()
{
	return CVarInvertY.GetValueOnGameThread();
}
