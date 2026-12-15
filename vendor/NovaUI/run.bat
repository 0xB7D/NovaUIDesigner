@echo off
setlocal
cd /d "%~dp0"
set "TARGET=NovaApp"
if /I "%~1"=="showcase" (
    set "TARGET=NovaShowcase"
) else if not "%~1"=="" if /I not "%~1"=="app" (
    echo Usage: run.bat [app^|showcase]
    exit /b 1
)
if not exist build\%TARGET%.exe (
    call build.bat %~1
    if errorlevel 1 exit /b 1
)
start "" "%~dp0build\%TARGET%.exe"
