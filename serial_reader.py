"""
AgriMind Arduino Serial Reader
Reads JSON from Arduino and posts to Flask server.

Usage:
  python serial_reader.py
  ARDUINO_PORT=/dev/ttyACM0 python serial_reader.py
"""
import serial, json, time, requests, sys, os

API_URL    = "http://localhost:5000/analyze"
PORT       = os.environ.get("ARDUINO_PORT", "COM5")
BAUD_RATE  = 9600

print(f"AgriMind Serial Reader | Port: {PORT} | API: {API_URL}")
print("Ctrl+C to stop\n")

try:
    arduino = serial.Serial(PORT, BAUD_RATE, timeout=3)
    time.sleep(2)
    print(f"Connected on {PORT}")
except serial.SerialException as e:
    print(f"ERROR: {e}")
    print(f"Try: ARDUINO_PORT=/dev/ttyACM0 python serial_reader.py")
    sys.exit(1)

while True:
    try:
        raw = arduino.readline().decode("utf-8", errors="ignore").strip()
        if not raw.startswith("{"):
            continue
        data = json.loads(raw)
        if all(k in data for k in ["soil_temp","air_temp","humidity","moisture"]):
            data.setdefault("symptoms", "")
            print(f"[SENSOR] {json.dumps(data)}")
            resp = requests.post(API_URL, json=data, timeout=10)
            r = resp.json()
            print(f"  Crop: {r['crop']['recommendation']} | Irr: {r['irrigation']['status']} | Risk: {r['disease']['risk_level']}")
    except json.JSONDecodeError:
        pass
    except requests.exceptions.ConnectionError:
        print("[API] Flask not running on port 5000")
        time.sleep(3)
    except KeyboardInterrupt:
        arduino.close()
        print("\nStopped.")
        break
