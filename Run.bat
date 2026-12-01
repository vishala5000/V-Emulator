@echo off
setlocal
set D=%~dp0
if /i "%PROCESSOR_ARCHITECTURE%"=="AMD64" goto x64
if /i "%PROCESSOR_ARCHITEW6432%"=="AMD64" goto x64
if exist "%D%VEmulator-x86.exe" (start "" "%D%VEmulator-x86.exe" %*) else (start "" "%D%VEmulator.exe" %*)
goto :eof
:x64
start "" "%D%VEmulator.exe" %*
