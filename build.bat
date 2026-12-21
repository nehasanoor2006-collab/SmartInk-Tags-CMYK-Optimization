@echo off
echo ========================================================
echo Building SmartInk Tags - ML, 3D Simulation & RL Edition
echo ========================================================

set CC=gcc
set CFLAGS=-Wall -Wextra -O2 -Iinclude
set LDFLAGS=-Llib -lfreeglut -lopengl32 -lglu32 -lm

echo Compiling C source files with GCC and FreeGLUT...
%CC% %CFLAGS% src\main.c src\dashboard.c src\navigation.c src\printer_input.c src\optimization.c src\color_conversion.c src\ml_classifier.c src\rl_optimizer.c src\sim3d.c -o smartink_tags.exe %LDFLAGS%

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================================
    echo BUILD SUCCESSFUL! Created smartink_tags.exe
    echo ========================================================
    echo Starting SmartInk Tags application...
    smartink_tags.exe
) else (
    echo.
    echo BUILD FAILED! Check error messages above.
)
pause
