@echo off
rem Borderline on the owner's PC: a double click starts the job runner in this window. Closing the window stops it.
title Borderline
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\pc\run_jobs.ps1"
echo.
pause
