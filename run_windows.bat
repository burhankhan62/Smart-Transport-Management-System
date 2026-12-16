@echo off
cd /d "%~dp0"
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic src/main.cpp src/graph.cpp src/system.cpp -o smart_transport.exe
if errorlevel 1 (pause & exit /b 1)
smart_transport.exe %*
pause
