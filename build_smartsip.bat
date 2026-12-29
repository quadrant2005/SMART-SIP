@echo off
if not exist "%~dp0build_logs" mkdir "%~dp0build_logs"
call "%~dp0build_core.bat" > "%~dp0build_logs\run.log" 2>&1
