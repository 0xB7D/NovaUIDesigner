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
set "TARGET=NovaApp"
set "APP_SOURCES=main.cpp platform\app_frame.cpp platform\win32\application.cpp platform\win32\entry.cpp"
if /I "%~1"=="showcase" (
    set "TARGET=NovaShowcase"
    set "APP_SOURCES=demo\main_win32.cpp demo\showcase.cpp"
) else if not "%~1"=="" if /I not "%~1"=="app" (
    echo Usage: build.bat [app^|showcase]
    exit /b 1
)
cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD /DUNICODE /D_UNICODE /Iinclude /Ithird_party /Ithird_party\backends /Idemo /Fobuild\ /Febuild\%TARGET%.exe src\animation.cpp src\theme.cpp src\titlebar.cpp src\widgets.cpp src\textbox.cpp src\advanced.cpp src\components.cpp src\inputs.cpp src\layout.cpp src\structure.cpp src\workspace.cpp src\forms.cpp src\collection.cpp %APP_SOURCES% third_party\imgui.cpp third_party\imgui_draw.cpp third_party\imgui_tables.cpp third_party\imgui_widgets.cpp third_party\backends\imgui_impl_win32.cpp third_party\backends\imgui_impl_dx11.cpp /link /SUBSYSTEM:WINDOWS d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib user32.lib gdi32.lib imm32.lib shell32.lib
if errorlevel 1 exit /b 1
echo Built build\%TARGET%.exe
exit /b 0
:missing
echo Install Visual Studio 2022 or Build Tools with the Desktop development with C++ workload.
exit /b 1
