@echo off
chcp 65001 >nul
if not exist bin mkdir bin
echo Compilando Proyecto 2 - Libreria de Grafos...
g++ -std=c++17 -Wall -Wextra -O2 -static -Iinclude src/main.cpp -o bin/grafos_demo.exe
if %errorlevel% neq 0 (
    echo [ERROR] Fallo la compilacion.
    if not "%1"=="nopause" pause
    exit /b %errorlevel%
)
echo [OK] Compilado en bin\grafos_demo.exe
if not "%1"=="nopause" pause
