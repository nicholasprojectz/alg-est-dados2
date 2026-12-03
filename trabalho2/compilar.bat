@echo off
cd /d "%~dp0"
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic Trabalho_Algoritmos_II.c -o trabalho.exe
if errorlevel 1 (
    echo Falha na compilacao. Confira se gcc esta instalado e disponivel no PATH.
    pause
    exit /b 1
)
echo Compilado. Abrindo o programa...
trabalho.exe
pause
