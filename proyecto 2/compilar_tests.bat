@echo off
chcp 65001 >nul
if not exist bin mkdir bin
echo Compilando pruebas de la libreria de grafos...
g++ -std=c++17 -Wall -Wextra -O2 -static -Iinclude tests/test_grafo.cpp -o bin/test_grafo.exe
if %errorlevel% neq 0 (
    echo [ERROR] Fallo la compilacion de las pruebas.
    if not "%1"=="nopause" pause
    exit /b %errorlevel%
)
echo Ejecutando pruebas...
bin\test_grafo.exe
if %errorlevel% neq 0 (
    echo [ERROR] Alguna prueba fallo.
    if not "%1"=="nopause" pause
    exit /b %errorlevel%
)
echo [OK] Todas las pruebas finalizaron correctamente.
if not "%1"=="nopause" pause
