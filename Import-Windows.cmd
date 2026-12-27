@echo off
setlocal
cd /d "%~dp0"
set "GAME=%~1"
if not defined GAME set "GAME=%~dp0POLYBIUS_v6-1.zip"
if not exist "%GAME%" (
 echo Drag the original POLYBIUS_v6-1.zip onto Import-Windows.cmd.
 goto fail
)
if not exist "%~dp0import61.py" (
 echo Extract the whole setup ZIP first. Keep import61.py beside this file.
 goto fail
)
py -3 -c "import sys;sys.exit(sys.version_info[:2] < (3,9))" >nul 2>&1
if not errorlevel 1 (
 py -3 "%~dp0import61.py" "%GAME%" "%~dp0private"
 goto result
)
python -c "import sys;sys.exit(sys.version_info[:2] < (3,9))" >nul 2>&1
if errorlevel 1 (
 echo Install Python 3.9 or later from https://www.python.org/downloads/ and try again.
 goto fail
)
python "%~dp0import61.py" "%GAME%" "%~dp0private"
:result
if errorlevel 1 (
 echo Import failed. Check your original unmodified v6.1 ZIP. Do not copy partial output.
 goto fail
)
echo Success. Copy private\poly61.bin to ux0:data/poly61/poly61.bin using VitaShell.
pause
exit /b 0
:fail
pause
exit /b 1
