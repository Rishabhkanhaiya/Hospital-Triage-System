@echo off
title Hospital Emergency Triage System
cls
echo ======================================================================
echo       HOSPITAL EMERGENCY TRIAGE & ACUITY SYSTEM (OOPS C++)
echo ======================================================================
echo.
echo  [1] Launch Desktop GUI Application (Full Visual Interface)
echo  [2] Launch Terminal CLI Console (Standard Menu Interface)
echo  [3] Recompile Both Applications (GUI + Console)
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
    echo [INFO] Compiling GUI application...
    g++ -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32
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
echo [1/2] Compiling GUI Application (HospitalTriageGUI.exe)...
g++ -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] GUI compiled cleanly!) else (echo     [ERROR] GUI compilation failed!)

echo [2/2] Compiling Console Application (simple_triage.exe)...
g++ -Wall -Wextra simple_emergency_triage.cpp -o simple_triage.exe
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] Console compiled cleanly!) else (echo     [ERROR] Console compilation failed!)

echo.
echo Recompilation complete!
pause
exit /b
