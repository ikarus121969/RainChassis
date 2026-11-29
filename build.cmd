@echo off
setlocal
set "RM_ARCH=%~1"
if /i "%RM_ARCH%"=="x86" goto setup
if /i "%RM_ARCH%"=="x64" goto setup
echo Usage: build.cmd x64 ^| x86
exit /b 2

:setup
set "RM_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%RM_VSWHERE%" exit /b 3
for /f "usebackq delims=" %%I in (`"%RM_VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "RM_VS=%%I"
if not defined RM_VS exit /b 3
call "%RM_VS%\VC\Auxiliary\Build\vcvarsall.bat" %RM_ARCH%
if errorlevel 1 exit /b 3
pushd "%~dp0"
if not exist "%RM_ARCH%\" mkdir "%RM_ARCH%"
cl.exe /nologo /std:c++17 /utf-8 /W4 /WX /O2 /MT /EHsc /LD /Fo"%RM_ARCH%\ChassisType.obj" ChassisType.cpp /link /OUT:"%RM_ARCH%\ChassisType.dll" ole32.lib oleaut32.lib wbemuuid.lib
set "RM_BUILD_STATUS=%errorlevel%"
popd
exit /b %RM_BUILD_STATUS%
