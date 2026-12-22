@echo off
setlocal
cd /d "%~dp0"
set "PYTHONPATH=%CD%\.deps"
python -c "import glfw, OpenGL.GL" 2>nul
if errorlevel 1 (
    python -m pip install --target .deps --upgrade -r requirements.txt
    if errorlevel 1 goto failed
)
python main.py %*
if not errorlevel 1 exit /b 0
:failed
pause
exit /b 1
