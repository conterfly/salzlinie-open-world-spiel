// ABSICHTLICH KAPUTT. Der Test SL.Core.001.BuildScriptFails erwartet, dass Tools/Build.ps1
// an dieser Datei scheitert, Exitcode 1 liefert und die Fehlerzeile protokolliert.

#include "Modules/ModuleManager.h"

static const int DeliberateSyntaxError = ;

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, BuildProbe, "BuildProbe");
