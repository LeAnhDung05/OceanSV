@echo off
setlocal EnableExtensions
cd /d "%~dp0.."
set "PROJECT=%CD%\OceanSurvival.uproject"
if not defined UE_ROOT (
    if exist "D:\UE5\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" (
        set "UE_ROOT=D:\UE5\UE_5.9"
    ) else (
        set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
    )
)
set "BUILD=%UE_ROOT%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
set "CMD=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set "UAT=%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat"
if not exist "%BUILD%" goto missing
if not exist "%CMD%" goto missing
if not exist "%EDITOR%" goto missing

echo [1/3] Bien dich OceanSurvivalEditor cho Win64
call "%BUILD%" OceanSurvivalEditor Win64 Development -Project="%PROJECT%" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=1 -NoUBA
if errorlevel 1 goto failed

echo [2/3] Chuan bi vat lieu
"%CMD%" "%PROJECT%" -run=OceanPrepare -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput
if errorlevel 1 goto failed
for %%I in (DA_OceanLook T_Surf15 M_Shore M_Light M_Tropics15 M_Leaves15 M_Coast15 M_Water15 M_Flow15 M_Cirrus15) do if not exist "%CD%\Content\OceanMaterials\%%I.uasset" goto failed
for %%I in (SM_Bamboo SM_GrassA SM_Cinnamon SM_StoneA SM_FineGrass) do if not exist "%CD%\Content\OceanGrove\%%I.uasset" goto failed
for %%I in (CR_Riu_Phai CR_Giao_Trai SK_Riu_Phai SK_Giao_Trai Skeleton_Riu_Phai Skeleton_Giao_Trai) do if not exist "%CD%\Content\OceanRigs\%%I.uasset" goto failed
for %%I in (Fingers.osf Island.osm Interface12.png) do if not exist "%CD%\Content\Art\%%I" goto failed

if /i "%~1"=="package" goto package
if /i "%~1"=="editor" goto editor
if /i "%~1"=="test" goto test

echo [3/3] Khoi dong ban choi thu
set "OCEAN_VISUALS="
if /i "%~1"=="reference" set "OCEAN_VISUALS=-OceanReference"
start "" "%EDITOR%" "%PROJECT%" -game %OCEAN_VISUALS% -AsyncTextureCompilation=0 -windowed -ResX=1440 -ResY=810 -log
exit /b 0

:editor
echo [3/3] Mo Unreal Editor
start "" "%EDITOR%" "%PROJECT%"
exit /b 0

:test
echo [3/3] Chay kiem thu Unreal
"%CMD%" "%PROJECT%" -unattended -nop4 -nosplash -NullRHI -nosound -stdout -FullStdOutLogOutput -ExecCmds="Automation RunTests OceanSurvival" -TestExit="Automation Test Queue Empty" -ReportExportPath="%CD%\Saved\TestReport"
if errorlevel 1 goto failed
exit /b 0

:package
echo [3/3] Dong goi Windows x64
call "%UAT%" BuildCookRun -project="%PROJECT%" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive -archivedirectory="%CD%\Builds" -prereqs -utf8output -unattended
if errorlevel 1 goto failed
if not exist "%CD%\Builds\Windows\OceanSurvival.exe" goto failed
echo Ban game nam trong Builds\Windows
exit /b 0

:missing
echo Khong tim thay Unreal Engine 5.9 tai "%UE_ROOT%".
echo Neu da cai o noi khac, hay dat bien UE_ROOT den thu muc UE_5.9.
exit /b 2

:failed
echo Tac vu khong thanh cong. Kiem tra dong loi dau tien va Saved\Logs.
exit /b 1
