@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Generate-ProjectFiles.ps1" %*
set "GenerateExit=%ERRORLEVEL%"
rem Keep the result visible in Explorer and allow unattended calls.
if not defined GENERATE_PROJECT_FILES_NO_PAUSE pause
exit /b %GenerateExit%
