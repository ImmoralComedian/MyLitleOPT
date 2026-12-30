@echo off
setlocal DisableDelayedExpansion
"%~dp0MyLitleOPT-Setup.exe" check "%~dp0."
exit /b %errorlevel%
