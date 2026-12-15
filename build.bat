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
set "N=vendor\NovaUI"
cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MD /DUNICODE /D_UNICODE /I"%N%\include" /I"%N%\third_party" /I"%N%\third_party\backends" /Isrc /Fobuild\ /Febuild\NovaUIDesigner.exe src\model.cpp src\designer.cpp src\widgets_designer.cpp src\main_win32.cpp %N%\src\animation.cpp %N%\src\theme.cpp %N%\src\titlebar.cpp %N%\src\widgets.cpp %N%\src\textbox.cpp %N%\src\advanced.cpp %N%\src\components.cpp %N%\src\inputs.cpp %N%\src\layout.cpp %N%\src\structure.cpp %N%\src\workspace.cpp %N%\src\forms.cpp %N%\src\collection.cpp %N%\third_party\imgui.cpp %N%\third_party\imgui_draw.cpp %N%\third_party\imgui_tables.cpp %N%\third_party\imgui_widgets.cpp %N%\third_party\backends\imgui_impl_win32.cpp %N%\third_party\backends\imgui_impl_dx11.cpp /link /SUBSYSTEM:WINDOWS d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib user32.lib gdi32.lib imm32.lib shell32.lib
if errorlevel 1 exit /b 1
echo Built build\NovaUIDesigner.exe
exit /b 0
:missing
echo Install Visual Studio 2022 Build Tools with Desktop development with C++.
exit /b 1
