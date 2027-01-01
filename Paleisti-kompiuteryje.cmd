@echo off
rem Atidaro "Skydeli" kompiuterio lange: kaireje ekranas, desineje prietaisu skydelis.
cd /d "%~dp0programa"
if not exist "..\..\kuras_app\.venv\Scripts\pythonw.exe" goto truksta
if not exist "build\draw.dll" goto truksta
start "" "..\..\kuras_app\.venv\Scripts\pythonw.exe" tools\preview.py
exit /b 0
:truksta
echo Truksta failu: zr. programa\README.md.
pause
exit /b 1
