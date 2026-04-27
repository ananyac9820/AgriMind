#!/bin/bash
set -e
echo "Compiling C++ engine..."
cd ../cpp_engine
g++ -O2 -std=c++17 -o agrimind_engine agrimind_engine.cpp
echo "OK"
cd ../flask_app

echo "Installing Python deps..."
pip install -r requirements.txt -q

echo ""
echo "Starting Flask on http://localhost:5000"
echo "For Arduino: ARDUINO_PORT=/dev/ttyACM0 python serial_reader.py"
echo ""
python app.py
