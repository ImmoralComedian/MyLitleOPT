@echo off
setlocal DisableDelayedExpansion
rem Release this batch file before uninstall can remove it. The last argument is the package folder.
(goto) 2>nul & cd /d "%TEMP%" & "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $source=[Environment]::GetCommandLineArgs()[-1]; $p=Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString()+'.exe'); try { [IO.File]::Copy((Join-Path $source 'MyLitleOPT-Setup.exe'),$p); & $p 'uninstall' $source; $rc=$LASTEXITCODE } finally { if ([IO.File]::Exists($p)) { [IO.File]::Delete($p) } }; exit $rc; # folder argument" "%~dp0."
