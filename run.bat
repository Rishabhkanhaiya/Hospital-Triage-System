@echo off
title Hospital Emergency Command Center & Triage System (Pure C++17)
cls
echo ======================================================================
echo   HOSPITAL EMERGENCY TRIAGE & ACUITY SYSTEM (PURE C++17)
echo   Full-Stack Clinical Command Center (Crow REST API + Web UI)
echo ======================================================================
echo.
echo  [1] Launch Hospital Web Command Center (http://localhost:8080)
echo  [2] Recompile C++17 Server (backend_server.cpp -> HospitalTriageServer.exe)
echo  [0] Exit
echo.
echo ======================================================================
set /p choice="Enter choice (1, 2, or 0) [Default: 1]: "

if "%choice%"=="" set choice=1
if "%choice%"=="1" goto run_web_server
if "%choice%"=="2" goto recompile
if "%choice%"=="0" exit /b

:run_web_server
if not exist HospitalTriageServer.exe (
    echo [INFO] Compiling C++17 REST API Server (Crow + Asio)...
    g++ -std=c++17 -O2 -I. -I./include backend_server.cpp -o HospitalTriageServer.exe -mwindows -lws2_32 -lmswsock
)
start "" HospitalTriageServer.exe
timeout /t 1 /nobreak >nul
start "" http://localhost:8080
exit /b

:recompile
echo [INFO] Compiling C++17 REST API Server (HospitalTriageServer.exe)...
g++ -std=c++17 -O2 -I. -I./include backend_server.cpp -o HospitalTriageServer.exe -mwindows -lws2_32 -lmswsock
if %ERRORLEVEL% EQU 0 (echo     [SUCCESS] C++ REST API Server compiled cleanly!) else (echo     [ERROR] Server compilation failed!)
echo.
pause
exit /b
