@echo off
cd /d "%~dp0"
engine3d.exe --robot-hand-demo --show-hierarchy
if errorlevel 1 pause
