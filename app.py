from flask import Flask, render_template, jsonify
import threading
import json
import time

app = Flask(__name__)

# ── Shared state ─────────────────────────────────────────────────────
ZERO = {"soil_temp": 0, "air_temp": 0, "humidity": 0, "moisture": 0, "timestamp": None}
latest_sensor = dict(ZERO)
sensor_history = []
serial_lock = threading.Lock()
arduino_connected = False

# ── Serial reader ────────────────────────────────────────────────────
def read_serial():
    global latest_sensor, sensor_history, arduino_connected
    import serial
    PORT = 'COM8'
    while True:
        try:
            print(f"Connecting to {PORT}...")
            arduino = serial.Serial(PORT, 9600, timeout=2)
            print("Arduino connected.")
            arduino_connected = True
            while True:
                line = arduino.readline().decode('utf-8').strip()
                if line.startswith('{'):
                    data = json.loads(line)
                    data['timestamp'] = time.time()
                    with serial_lock:
                        latest_sensor = data
                        sensor_history.append(data)
                        if len(sensor_history) > 20:
                            sensor_history.pop(0)
        except Exception as e:
            print(f"Arduino disconnected: {e}")
            arduino_connected = False
            with serial_lock:
                latest_sensor = dict(ZERO)
            time.sleep(3)

t = threading.Thread(target=read_serial, daemon=True)
t.start()

# ── Helpers ──────────────────────────────────────────────────────────
def irrigation_status(moisture):
    if moisture < 30:   return {"status": "IRRIGATE NOW", "urgency": "critical", "action": "Irrigate within 6 hours — apply 25-35mm"}
    elif moisture < 50: return {"status": "LOW",          "urgency": "warning",  "action": "Schedule irrigation within 24 hours"}
    elif moisture < 70: return {"status": "OPTIMAL",      "urgency": "good",     "action": "No action needed"}
    else:               return {"status": "EXCESS",       "urgency": "warning",  "action": "Reduce irrigation — risk of waterlogging"}

def crop_recommendation(temp, humidity, moisture):
    if temp > 30 and humidity < 50:  return {"crop": "Groundnut", "confidence": 75, "alternatives": ["Soybean", "Mung Bean"]}
    elif humidity > 70:              return {"crop": "Rice",      "confidence": 82, "alternatives": ["Sugarcane", "Jute"]}
    elif temp < 25:                  return {"crop": "Wheat",     "confidence": 79, "alternatives": ["Barley", "Mustard"]}
    else:                            return {"crop": "Maize",     "confidence": 71, "alternatives": ["Sorghum", "Cotton"]}

def disease_risk(temp, humidity):
    score = 0
    if humidity > 70: score += 4
    if temp > 30:     score += 3
    if score >= 6:    return {"level": "HIGH",   "color": "critical", "action": "Apply preventive fungicide immediately"}
    elif score >= 3:  return {"level": "MEDIUM", "color": "warning",  "action": "Increase field monitoring frequency"}
    else:             return {"level": "LOW",    "color": "good",     "action": "Continue standard monitoring protocol"}

# ── Routes ────────────────────────────────────────────────────────────
@app.route('/')
def index():           return render_template('index.html')
@app.route('/dashboard')
def dashboard():       return render_template('dashboard.html')
@app.route('/recommendations')
def recommendations(): return render_template('recommendations.html')
@app.route('/how-it-works')
def how_it_works():    return render_template('how_it_works.html')
@app.route('/research')
def research():        return render_template('research.html')
@app.route('/about')
def about():           return render_template('about.html')
@app.route('/contact')
def contact():         return render_template('contact.html')

# ── API ───────────────────────────────────────────────────────────────
@app.route('/api/sensor')
def api_sensor():
    global arduino_connected
    with serial_lock:
        data = dict(latest_sensor)
    if not arduino_connected:
        return jsonify({
            "connected": False,
            "sensors": data,
            "irrigation": {"status": "NO SIGNAL", "urgency": "critical", "action": "Connect Arduino to get live data"},
            "crop":       {"crop": "--", "confidence": 0, "alternatives": []},
            "disease":    {"level": "--", "color": "good", "action": "No data"},
            "fertilizer": {"type": "--", "qty": "--", "timing": "--"}
        })
    irr  = irrigation_status(data['moisture'])
    crop = crop_recommendation(data['soil_temp'], data['humidity'], data['moisture'])
    dis  = disease_risk(data['air_temp'], data['humidity'])
    return jsonify({
        "connected": True,
        "sensors": data,
        "irrigation": irr,
        "crop": crop,
        "disease": dis,
        "fertilizer": {"type": "Ammonium Nitrate", "qty": "20 kg/acre", "timing": "Top dress immediately"}
    })

@app.route('/api/history')
def api_history():
    with serial_lock:
        h = list(sensor_history)
    return jsonify(h)

if __name__ == '__main__':
    app.run(debug=False, port=5000)