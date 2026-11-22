@echo off
echo ========================================================
echo Building SmartInk Tags - CMY/CMYK Ink Optimization
echo ========================================================

set CC=gcc
set CFLAGS=-Wall -Wextra -O2 -Iinclude
set LDFLAGS=-Llib -lfreeglut -lopengl32 -lglu32

echo Compiling C source files with GCC and FreeGLUT...
%CC% %CFLAGS% main.c dashboard.c optimization.c color_conversion.c -o smartink_tags.exe %LDFLAGS%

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
