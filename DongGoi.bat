@echo off
call "%~dp0Scripts\UE5.bat" package
if errorlevel 1 (
    pause
    exit /b 1
)
pause
