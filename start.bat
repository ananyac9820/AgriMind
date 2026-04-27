@echo off
echo ==========================================
echo  AgriMind - Smart Farming ADS System
echo ==========================================

echo.
echo [1/2] Compiling C++ engine...
cd ..\cpp_engine
g++ -O2 -std=c++17 -o agrimind_engine agrimind_engine.cpp
if errorlevel 1 (
    echo ERROR: Compilation failed.
    pause & exit /b 1
)
echo     OK
cd ..\flask_app

echo.
echo [2/2] Installing Python deps and starting Flask...
pip install -r requirements.txt -q

echo.
echo ==========================================
echo  Opening http://localhost:5000
echo ==========================================
echo.
echo For Arduino: open a NEW terminal and run:
echo   set ARDUINO_PORT=COM3
echo   python serial_reader.py
echo.
start http://localhost:5000
python app.py
