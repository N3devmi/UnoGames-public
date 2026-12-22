@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
node tools\build.cjs
set "result=%ERRORLEVEL%"
if not "%result%"=="0" echo Build failed.
pause
exit /b %result%
