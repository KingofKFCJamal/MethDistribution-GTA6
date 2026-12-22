@echo off
setlocal
cd /d "%~dp0"
if not defined VICEHOOK_SDK set "VICEHOOK_SDK=%~dp0vendor"
if not defined VSCMD_VER for /f "delims=" %%v in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do call "%%v\VC\Auxiliary\Build\vcvars64.bat"
if not exist build mkdir build
cd build
set "flags=/nologo /std:c++17 /EHsc /MT /O2 /DNOMINMAX /DWIN32_LEAN_AND_MEAN"
cl %flags% ..\tests\rules_test.cpp && rules_test.exe || exit /b 1
cl %flags% /LD /I"%VICEHOOK_SDK%\inc" ..\plugin.cpp user32.lib "%VICEHOOK_SDK%\lib\ViceHook.lib" /link /OUT:MethDistribution.asi || exit /b 1
dumpbin /dependents MethDistribution.asi

