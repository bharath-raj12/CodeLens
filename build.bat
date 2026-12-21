@echo off
setlocal
cd /d "%~dp0"
where gcc >nul 2>nul
if errorlevel 1 (
    echo GCC not found. Install MinGW-w64 and add its bin directory to PATH.
    exit /b 1
)
if not exist build mkdir build
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/main.c src/analyzer.c src/keywords.c src/report.c -o build/codelens.exe
if errorlevel 1 exit /b 1
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude tests/test_analyzer.c src/analyzer.c src/keywords.c src/report.c -o build/test_analyzer.exe
if errorlevel 1 exit /b 1
if /i "%~1"=="test" (
    build\test_analyzer.exe
    if errorlevel 1 exit /b 1
)
echo Build completed successfully.
exit /b 0
