@echo off
setlocal DisableDelayedExpansion
"%~dp0payload\python\python.exe" -I -B -X utf8 "%~dp0payload\runtime\settings166.py"
if errorlevel 1 (pause & exit /b 1)
exit /b 0
