<<<<<<< HEAD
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
=======
"""
AgriMind Flask Server
Serves the HTML dashboard and calls the C++ engine via subprocess.
Also generates PDF reports.
"""
import subprocess, json, os, tempfile, datetime
from flask import Flask, render_template, request, jsonify, send_file
from flask_cors import CORS

from reportlab.lib.pagesizes import A4
from reportlab.platypus import (SimpleDocTemplate, Paragraph, Spacer, Table,
                                 TableStyle, PageBreak, HRFlowable)
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.lib import colors
from reportlab.lib.units import cm
from reportlab.lib.enums import TA_CENTER

app = Flask(__name__)
CORS(app)

import sys
_base = os.path.dirname(__file__)
_name = "agrimind_engine.exe" if sys.platform == "win32" else "agrimind_engine"
ENGINE_PATH = os.path.join(_base, "cpp_engine", _name)

# ── Palette ──────────────────────────────────
DARK_GREEN    = "#0A3323"
MOSS_GREEN    = "#839958"
BEIGE         = "#F7F4D5"
ROSY_BROWN    = "#D3968C"
MIDNIGHT_GREEN= "#105666"

def run_engine(data: dict) -> dict:
    input_json = json.dumps(data)
    try:
        result = subprocess.run(
            [ENGINE_PATH], input=input_json,
            capture_output=True, text=True, timeout=10
        )
        if result.returncode != 0:
            return {"error": result.stderr}
        return json.loads(result.stdout)
    except FileNotFoundError:
        return {"error": "C++ engine not found. Compile first: g++ -O2 -std=c++17 -o agrimind_engine agrimind_engine.cpp"}
    except Exception as e:
        return {"error": str(e)}

@app.route("/")
def index():
    return render_template("index.html")

@app.route("/health")
def health():
    return jsonify({"status": "ok", "engine": os.path.exists(ENGINE_PATH)})

@app.route("/analyze", methods=["POST"])
def analyze():
    data = request.get_json()
    data.setdefault("symptoms", "")
    result = run_engine(data)
    return jsonify(result)

@app.route("/report/pdf", methods=["POST"])
def generate_pdf():
    data = request.get_json()
    data.setdefault("symptoms", "")
    result = run_engine(data)
    if "error" in result:
        return jsonify(result), 500

    tmp = tempfile.NamedTemporaryFile(delete=False, suffix=".pdf")
    tmp.close()

    doc = SimpleDocTemplate(tmp.name, pagesize=A4,
        leftMargin=2*cm, rightMargin=2*cm, topMargin=2*cm, bottomMargin=2*cm)

    styles = getSampleStyleSheet()
    DG  = colors.HexColor(DARK_GREEN)
    MG  = colors.HexColor(MOSS_GREEN)
    BG  = colors.HexColor(BEIGE)
    RB  = colors.HexColor(ROSY_BROWN)
    MNG = colors.HexColor(MIDNIGHT_GREEN)

    title_s = ParagraphStyle('T', parent=styles['Title'], fontSize=26,
        textColor=DG, alignment=TA_CENTER, spaceAfter=4)
    sub_s = ParagraphStyle('S', parent=styles['Normal'], fontSize=11,
        textColor=MG, alignment=TA_CENTER, spaceAfter=16)
    h1_s = ParagraphStyle('H1', parent=styles['Heading1'], fontSize=13,
        textColor=DG, spaceBefore=14, spaceAfter=6)
    h2_s = ParagraphStyle('H2', parent=styles['Heading2'], fontSize=11,
        textColor=MNG, spaceBefore=8, spaceAfter=4)
    body_s = ParagraphStyle('B', parent=styles['Normal'], fontSize=10,
        leading=15, textColor=colors.HexColor('#2c2c2c'))
    small_s = ParagraphStyle('Sm', parent=styles['Normal'], fontSize=9,
        textColor=colors.HexColor('#666'))
    code_s = ParagraphStyle('C', parent=styles['Normal'], fontSize=9,
        fontName='Courier', backColor=colors.HexColor('#f0f4ee'), borderPad=5)

    def tbl_style(header_color):
        return TableStyle([
            ('BACKGROUND',(0,0),(-1,0), header_color),
            ('TEXTCOLOR',(0,0),(-1,0), colors.white),
            ('FONTNAME',(0,0),(-1,0),'Helvetica-Bold'),
            ('FONTSIZE',(0,0),(-1,-1), 9),
            ('ALIGN',(0,0),(-1,-1),'LEFT'),
            ('VALIGN',(0,0),(-1,-1),'MIDDLE'),
            ('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.HexColor('#f7f4d5'), colors.white]),
            ('GRID',(0,0),(-1,-1), 0.4, colors.HexColor('#ccc')),
            ('ROWHEIGHT',(0,0),(-1,-1), 18),
        ])

    ts = datetime.datetime.now().strftime("%d %B %Y, %H:%M")
    story = []

    story.append(Spacer(1, 0.8*cm))
    story.append(Paragraph("AgriMind", title_s))
    story.append(Paragraph("Smart Farming Advisory Report", sub_s))
    story.append(Paragraph(f"Generated: {ts}", sub_s))
    story.append(HRFlowable(width="100%", thickness=2, color=DG))
    story.append(Spacer(1, 0.4*cm))
    story.append(Paragraph(
        "Generated by the AgriMind C++ engine using 8 Advanced Data Structures: "
        "Persistent Decision Tree · Treap · Segment Tree · Fenwick Tree · "
        "Skew Heap · KD-Tree · DAG · DAWG. No ML libraries used.", small_s))
    story.append(Spacer(1, 0.6*cm))

    # Sensor table
    s = result['sensor']; ds = result['derived_soil']
    story.append(Paragraph("1. Sensor Readings & Derived Soil Parameters", h1_s))
    rows = [['Parameter','Value','Status'],
            ['Soil Temperature', f"{s['soil_temp']} °C", 'Normal' if 15<s['soil_temp']<35 else 'Check'],
            ['Air Temperature',  f"{s['air_temp']} °C",  'Normal' if 15<s['air_temp']<38 else 'High'],
            ['Humidity',         f"{s['humidity']} %",   'OK' if 40<s['humidity']<80 else 'Check'],
            ['Soil Moisture',    f"{s['moisture']} %",   'OK' if 40<s['moisture']<70 else ('Dry' if s['moisture']<=40 else 'Wet')],
            ['Nitrogen (N)',     f"{ds['N']} kg/ha",     'Good' if ds['N']>40 else 'Low'],
            ['Phosphorus (P)',   f"{ds['P']} kg/ha",     'Good' if ds['P']>20 else 'Low'],
            ['Potassium (K)',    f"{ds['K']} kg/ha",     'Good' if ds['K']>30 else 'Low'],
            ['Soil pH',         f"{ds['ph']:.2f}",       'Optimal' if 6<=ds['ph']<=7.5 else 'Adjust'],
            ['Soil Type',       ds['soil_type'],          '—'],
            ['Growth Stage',    ds['growth_stage'],       '—']]
    t = Table(rows, colWidths=[6*cm, 4*cm, 5.5*cm])
    t.setStyle(tbl_style(DG))
    story.append(t); story.append(Spacer(1, 0.4*cm))

    # Crop
    cr = result['crop']
    story.append(Paragraph("2. Crop Recommendation (Persistent Decision Tree)", h1_s))
    story.append(Paragraph(f"<b>Recommended:</b> {cr['recommendation']} — {cr['confidence']}% confidence", body_s))
    story.append(Paragraph(f"<b>Season:</b> {cr['season']}", body_s))
    story.append(Paragraph(f"<b>Reasoning:</b> {cr['reasoning']}", body_s))
    story.append(Paragraph(f"<b>Alternatives:</b> {', '.join(cr['alternatives'])}", body_s))
    story.append(Paragraph("Decision Tree Path:", h2_s))
    for step in cr['dt_path']:
        story.append(Paragraph(f"→ {step}", code_s))
    story.append(Spacer(1, 0.4*cm))

    # Irrigation
    irr = result['irrigation']
    story.append(Paragraph("3. Irrigation Advisory (Segment Tree + Fenwick Tree)", h1_s))
    story.append(Paragraph(f"<b>Status:</b> {irr['status']} | <b>Urgency:</b> {irr['urgency']}", body_s))
    story.append(Paragraph(f"<b>Action:</b> {irr['action']}", body_s))
    story.append(Paragraph(f"<b>Analysis:</b> {irr['reasoning']}", body_s))
    story.append(Paragraph(f"Avg moisture (Segment Tree): {irr['avg_moisture']:.1f}% | Violations (Fenwick): {irr['violation_pct']}%", body_s))
    story.append(Spacer(1, 0.4*cm))

    # Fertilizer
    fert = result['fertilizer']
    story.append(Paragraph("4. Fertilizer Recommendation (KD-Tree KNN, K=3)", h1_s))
    story.append(Paragraph(f"<b>Type:</b> {fert['type']} | <b>Quantity:</b> {fert['quantity']}", body_s))
    story.append(Paragraph(f"<b>Timing:</b> {fert['timing']} | <b>Method:</b> {fert['method']}", body_s))
    story.append(Paragraph(f"<b>KNN Analysis:</b> {fert['reasoning']}", body_s))
    story.append(Spacer(1, 0.4*cm))

    # Disease
    dis = result['disease']
    story.append(Paragraph("5. Disease & Pest Risk (DAWG + Decision Tree)", h1_s))
    story.append(Paragraph(f"<b>Risk Level:</b> {dis['risk_level']}", body_s))
    story.append(Paragraph(f"<b>Primary Risk:</b> {dis['primary_risk']}", body_s))
    story.append(Paragraph(f"<b>Action:</b> {dis['action']}", body_s))
    story.append(Paragraph(f"<b>Analysis:</b> {dis['reasoning']}", body_s))
    for m in dis['preventive_measures']:
        story.append(Paragraph(f"• {m}", body_s))
    story.append(Spacer(1, 0.4*cm))

    # Rotation
    story.append(Paragraph("6. Crop Rotation Plan (DAG Longest Path)", h1_s))
    rot = " → ".join([f"S{i+1}: {c}" for i,c in enumerate(result['rotation_plan'])])
    story.append(Paragraph(rot, body_s))
    story.append(Spacer(1, 0.4*cm))

    # Alerts
    story.append(Paragraph("7. Priority Alerts (Skew Heap)", h1_s))
    arows = [['Priority','Module','Status','Action']]
    for a in result['alerts']:
        arows.append([str(a['priority']), a['module'], a['status'], a['action']])
    at = Table(arows, colWidths=[2.5*cm, 3*cm, 4*cm, 6*cm])
    at.setStyle(tbl_style(MNG))
    story.append(at)

    # ADS table
    story.append(PageBreak())
    story.append(Paragraph("8. ADS Architecture Reference", h1_s))
    ads = [['Structure','Module','Complexity'],
           ['Persistent Decision Tree','Crop Recommendation','O(log n) predict'],
           ['Treap','Feature Selection','O(log n) insert'],
           ['Segment Tree','Irrigation History','O(log n) range'],
           ['Fenwick Tree (BIT)','Threshold Counting','O(log n) prefix'],
           ['Skew Heap','Alert Merging','O(log n) merge'],
           ['KD-Tree KNN','Fertilizer','O(log n) avg search'],
           ['DAG + Topo Sort','Crop Rotation','O(V + E)'],
           ['DAWG / Prefix Map','Symptom Match','O(|string|)']]
    adst = Table(ads, colWidths=[6*cm, 5*cm, 4.5*cm])
    adst.setStyle(tbl_style(colors.HexColor(MOSS_GREEN)))
    story.append(adst)

    story.append(Spacer(1, 1*cm))
    story.append(HRFlowable(width="100%", thickness=1, color=MG))
    story.append(Paragraph("AgriMind · ADS Major Project · C++ Engine · No ML Libraries",
        ParagraphStyle('ft', parent=small_s, alignment=TA_CENTER)))

    doc.build(story)
    fname = f"agrimind_report_{datetime.datetime.now().strftime('%Y%m%d_%H%M%S')}.pdf"
    return send_file(tmp.name, as_attachment=True, download_name=fname, mimetype='application/pdf')

if __name__ == "__main__":
    app.run(debug=True, port=5000)
>>>>>>> 16e2b253f418a8ad565e7ac3a6f4396e856da542
