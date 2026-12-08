@echo off
chcp 65001 >nul
call compilar.bat nopause
if %errorlevel% neq 0 (
    pause
    exit /b %errorlevel%
)
bin\grafos_demo.exe
pause
