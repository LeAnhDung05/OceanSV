@echo off
setlocal
cd /d "%~dp0.."
where cl.exe >nul 2>&1
if errorlevel 1 (
    echo Hay dung x64 Native Tools Command Prompt for VS 2022.
    exit /b 2
)
if not exist Saved\CoreTest mkdir Saved\CoreTest
pushd Saved\CoreTest
cl.exe /nologo /std:c++20 /EHsc /W4 /O2 /utf-8 /I ..\..\Source\OceanSurvival\Core ..\..\Source\OceanSurvival\Core\*.cpp ..\..\Tests\SurvivalTests.cpp ..\..\Tests\VisualTests.cpp /Fe:CoreTest.exe
if errorlevel 1 (
    popd
    exit /b 1
)
popd
Saved\CoreTest\CoreTest.exe
set "RESULT=%errorlevel%"
exit /b %RESULT%
