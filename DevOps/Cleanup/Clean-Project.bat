@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Clean-Project.ps1" %*
set "CleanExit=%ERRORLEVEL%"
if not defined CLEAN_PROJECT_NO_PAUSE pause
exit /b %CleanExit%
