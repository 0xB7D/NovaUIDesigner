@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>&1
if errorlevel 1 (
    if not exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" goto missing
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat"
)
where cl >nul 2>&1
if errorlevel 1 goto missing
if not exist build mkdir build
cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD /Iinclude /Ithird_party /Idemo /Fobuild\ /Febuild\nova_tests.exe src\animation.cpp src\theme.cpp src\titlebar.cpp src\widgets.cpp src\textbox.cpp src\advanced.cpp src\components.cpp src\inputs.cpp src\layout.cpp src\structure.cpp src\workspace.cpp src\forms.cpp src\collection.cpp demo\showcase.cpp tests\test_nova.cpp third_party\imgui.cpp third_party\imgui_draw.cpp third_party\imgui_tables.cpp third_party\imgui_widgets.cpp
if errorlevel 1 exit /b 1
build\nova_tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /EHsc /utf-8 /O1 /MD /Iinclude /Ithird_party /Fobuild\ /Febuild\nova_app_tests.exe platform\app_frame.cpp tests\test_app.cpp build\animation.obj build\theme.obj build\titlebar.obj build\widgets.obj build\textbox.obj build\advanced.obj build\components.obj build\inputs.obj build\layout.obj build\structure.obj build\workspace.obj build\forms.obj build\collection.obj build\imgui.obj build\imgui_draw.obj build\imgui_tables.obj build\imgui_widgets.obj
if errorlevel 1 exit /b 1
build\nova_app_tests.exe
exit /b %errorlevel%
:missing
echo Install Visual Studio 2022 or Build Tools with the Desktop development with C++ workload.
exit /b 1
