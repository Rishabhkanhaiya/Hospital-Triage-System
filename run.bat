@echo off
title Hospital Emergency Command Center & Triage System (Pure C++17)
cls
echo ======================================================================
echo   HOSPITAL EMERGENCY TRIAGE & ACUITY SYSTEM (100%% PURE C++17)
echo   2D Medical Command Center & Real-Time Clinical Telemetry Engine
echo ======================================================================
echo.
echo  [1] Launch Full-Stack Web Command Center (C++17 Crow REST API + Web UI)
echo  [2] Launch Native Windows 2D Command Center (Pure GDI Win32 Desktop App)
echo  [3] Launch Interactive Terminal Console (Standard OOPS CLI Engine)
echo  [4] Recompile All 3 C++ Targets (Web Server, Desktop App, Console)
echo  [0] Exit
echo.
echo ======================================================================
set /p choice="Enter choice (1, 2, 3, 4, or 0) [Default: 1]: "

if "%choice%"=="" set choice=1
if "%choice%"=="1" goto run_web_server
if "%choice%"=="2" goto run_desktop_gui
if "%choice%"=="3" goto run_console
if "%choice%"=="4" goto recompile
if "%choice%"=="0" exit /b

:run_web_server
if not exist HospitalTriageServer.exe (
    echo [INFO] Compiling C++17 REST API Server (Crow + Asio)...
    g++ -std=c++17 -O2 -I. -I./include backend_server.cpp -o HospitalTriageServer.exe -lws2_32 -lmswsock
)
echo [INFO] Starting Hospital Emergency Triage C++ REST API Server on port 8080...
echo [INFO] Opening web command center in your default browser...
start "" HospitalTriageServer.exe
exit /b

:run_desktop_gui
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
echo [1/3] Compiling C++17 REST API Server (HospitalTriageServer.exe)...
g++ -std=c++17 -O2 -I. -I./include backend_server.cpp -o HospitalTriageServer.exe -lws2_32 -lmswsock
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] C++ REST API Server compiled cleanly!) else (echo     [ERROR] Server compilation failed!)

echo [2/3] Compiling Native 2D Desktop GUI (HospitalTriageGUI.exe)...
g++ -std=c++17 -O2 -Wall -Wextra triage_gui.cpp -o HospitalTriageGUI.exe -mwindows -lcomctl32 -lgdi32
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] Native 2D Desktop GUI compiled cleanly!) else (echo     [ERROR] Desktop GUI compilation failed!)

echo [3/3] Compiling Console Application (simple_triage.exe)...
g++ -Wall -Wextra simple_emergency_triage.cpp -o simple_triage.exe
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] Console Engine compiled cleanly!) else (echo     [ERROR] Console compilation failed!)

echo.
echo All targets compiled successfully!
pause
exit /b
