@echo off
call "%~dp0Scripts\UE5.bat" play
if errorlevel 1 (
    pause
    exit /b 1
)
