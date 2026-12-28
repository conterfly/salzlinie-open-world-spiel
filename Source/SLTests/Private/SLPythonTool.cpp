#include "SLPythonTool.h"

#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"

int32 FSLPythonTool::Run(const TCHAR* Script, const FString& Arguments, FString& OutOutput)
{
	const TCHAR* const PythonExe = PLATFORM_WINDOWS ? TEXT("Win64/python.exe") : TEXT("Linux/bin/python3");
	const FString PythonFile = FPaths::ConvertRelativePathToFull(FPaths::EngineDir() / TEXT("Binaries/ThirdParty/Python3") / PythonExe);
	const FString ScriptFile = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Tools") / Script);
	for (const FString& File : { PythonFile, ScriptFile })
	{
		if (!FPaths::FileExists(File))
		{
			OutOutput = FString::Printf(TEXT("%s fehlt"), *File);
			return -1;
		}
	}

	int32 ExitCode = -1;
	FString Errors;
	if (!FPlatformProcess::ExecProcess(*PythonFile, *FString::Printf(TEXT("\"%s\" %s"), *ScriptFile, *Arguments), &ExitCode, &OutOutput, &Errors))
	{
		OutOutput = FString::Printf(TEXT("%s startet nicht"), *PythonFile);
		return -1;
	}
	OutOutput += Errors;
	return ExitCode;
}
