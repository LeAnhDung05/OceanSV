@echo off
call "%~dp0Scripts\UE5.bat" reference
if errorlevel 1 (
    pause
    exit /b 1
)
