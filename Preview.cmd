@echo off
setlocal
powershell.exe -NoProfile -File "%~dp0Tools\Build.ps1" -Launch %*
if errorlevel 1 pause
