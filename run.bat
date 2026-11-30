@echo off
title Hospital Emergency Command Center & Triage System
cls
echo ======================================================================
echo   HOSPITAL 2D COMMAND CENTER & EMERGENCY TRIAGE SYSTEM (OOPS C++17)
echo ======================================================================
echo.
echo  [1] Launch 2D Medical Command Center (Advanced Visual GUI)
echo  [2] Launch Interactive Terminal Console (Standard CLI)
echo  [3] Recompile Both Applications (C++17 GUI + Console)
echo  [0] Exit
echo.
echo ======================================================================
set /p choice="Enter choice (1, 2, 3, or 0) [Default: 1]: "

if "%choice%"=="" set choice=1
if "%choice%"=="1" goto run_gui
if "%choice%"=="2" goto run_console
if "%choice%"=="3" goto recompile
if "%choice%"=="0" exit /b

:run_gui
if not exist HospitalTriageGUI.exe (
    echo [INFO] Compiling 2D Command Center GUI application...
    g++ -std=c++17 -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32
)
start "" HospitalTriageGUI.exe
exit /b

:run_console
if not exist simple_triage.exe (
    echo [INFO] Compiling Console application...
    g++ -Wall -Wextra simple_emergency_triage.cpp -o simple_triage.exe
)
simple_triage.exe
pause
exit /b

:recompile
echo [1/2] Compiling 2D Command Center GUI (HospitalTriageGUI.exe)...
g++ -std=c++17 -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] 2D Command Center GUI compiled cleanly!) else (echo     [ERROR] GUI compilation failed!)

echo [2/2] Compiling Console Application (simple_triage.exe)...
g++ -Wall -Wextra simple_emergency_triage.cpp -o simple_triage.exe
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] Console compiled cleanly!) else (echo     [ERROR] Console compilation failed!)

echo.
echo Recompilation complete!
pause
exit /b
