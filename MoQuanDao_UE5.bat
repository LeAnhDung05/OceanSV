@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "PROJECT=%~dp0..\OceanSV_DoHoa\OceanSurvival_DoHoa.uproject"
if not defined UE_ROOT (
    if exist "D:\UE5\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" (
        set "UE_ROOT=D:\UE5\UE_5.9"
    ) else (
        set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
    )
)
set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%EDITOR%" (
    echo Khong tim thay UnrealEditor.exe tai "%EDITOR%".
    pause
    exit /b 1
)
echo Dang mo toan canh quan dao Ocean Survival trong Unreal Engine 5.9...
start "" "%EDITOR%" "%PROJECT%" "/Game/OceanShowcase/L_QuanDao_TongThe"
exit /b 0
