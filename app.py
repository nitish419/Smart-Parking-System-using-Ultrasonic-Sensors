import streamlit as st
import serial
import time
import random

# Page configuration
st.set_page_config(page_title="Car Sensor Proximity UI", layout="wide")
st.title("🚗 Car 360° Proximity & Sensor Monitor")

# UI Placeholders
status_text = st.empty()
st.markdown("### Top-Down Car Radar View")
radar_view = st.empty()
st.markdown("---")
col1, col2, col3, col4 = st.columns(4)
m_front = col1.empty()
m_back = col2.empty()
m_left = col3.empty()
m_right = col4.empty()

# Hardware connection setup
port = 'COM3'
try:
    ser = serial.Serial(port, 115200, timeout=1)
    st.sidebar.success(f"🔌 Connected to Hardware on {port}")
    is_connected = True
except Exception:
    st.sidebar.warning(f"⚠️ Hardware not found on {port}. Running Simulation Demo Mode.")
    is_connected = False

def generate_car_radar_html(f_state, b_state, l_state, r_state):
    f_color = "#ff4b4b" if f_state == "1" else "#4bff4b"
    b_color = "#ff4b4b" if b_state == "1" else "#4bff4b"
    l_color = "#ff4b4b" if l_state == "1" else "#4bff4b"
    r_color = "#ff4b4b" if r_state == "1" else "#4bff4b"

    # NOTE: Every single line here starts at column 0 (flush left) to prevent Markdown code block conversion!
    html = f"""<div style="display: flex; justify-content: center; align-items: center; background-color: #1a1a1a; padding: 30px; border-radius: 15px; border: 2px solid #333;">
<svg viewBox="0 0 300 400" width="280" height="360" xmlns="http://www.w3.org/2000/svg">
<path d="M 90 40 Q 150 15 210 40" fill="none" stroke="{f_color}" stroke-width="6" stroke-linecap="round"/>
<path d="M 110 55 Q 150 35 190 55" fill="none" stroke="{f_color}" stroke-width="4" stroke-linecap="round"/>
<text x="150" y="25" fill="{f_color}" font-family="sans-serif" font-size="12" font-weight="bold" text-anchor="middle">FRONT: {'OCCUPIED' if f_state == '1' else 'FREE'}</text>
<path d="M 90 360 Q 150 385 210 360" fill="none" stroke="{b_color}" stroke-width="6" stroke-linecap="round"/>
<path d="M 110 345 Q 150 365 190 345" fill="none" stroke="{b_color}" stroke-width="4" stroke-linecap="round"/>
<text x="150" y="392" fill="{b_color}" font-family="sans-serif" font-size="12" font-weight="bold" text-anchor="middle">BACK: {'OCCUPIED' if b_state == '1' else 'FREE'}</text>
<line x1="75" y1="120" x2="55" y2="120" stroke="{l_color}" stroke-width="4" stroke-linecap="round"/>
<line x1="75" y1="200" x2="40" y2="200" stroke="{l_color}" stroke-width="4" stroke-linecap="round"/>
<line x1="75" y1="280" x2="55" y2="280" stroke="{l_color}" stroke-width="4" stroke-linecap="round"/>
<line x1="225" y1="120" x2="245" y2="120" stroke="{r_color}" stroke-width="4" stroke-linecap="round"/>
<line x1="225" y1="200" x2="260" y2="200" stroke="{r_color}" stroke-width="4" stroke-linecap="round"/>
<line x1="225" y1="280" x2="245" y2="280" stroke="{r_color}" stroke-width="4" stroke-linecap="round"/>
<rect x="85" y="80" width="130" height="240" rx="35" fill="#2c2c2c" stroke="#555" stroke-width="3"/>
<rect x="75" y="110" width="12" height="40" rx="4" fill="#111"/>
<rect x="213" y="110" width="12" height="40" rx="4" fill="#111"/>
<rect x="75" y="250" width="12" height="40" rx="4" fill="#111"/>
<rect x="213" y="250" width="12" height="40" rx="4" fill="#111"/>
<path d="M 95 135 Q 150 115 205 135 L 195 175 L 105 175 Z" fill="#151515" stroke="#444" stroke-width="2"/>
<path d="M 95 265 Q 150 285 205 265 L 195 225 L 105 225 Z" fill="#151515" stroke="#444" stroke-width="2"/>
<rect x="105" y="175" width="90" height="50" fill="#151515" stroke="#444" stroke-width="2"/>
<path d="M 85 140 L 68 145 L 85 155 Z" fill="#333"/>
<path d="M 215 140 L 232 145 L 215 155 Z" fill="#333"/>
</svg>
</div>"""
    return html

# Main Loop
while True:
    f, b, l, r = "0", "0", "0", "0"
    
    if is_connected:
        if ser.in_waiting > 0:
            line = ser.readline().decode('utf-8').rstrip()
            if line.startswith("DATA:"):
                try:
                    f, b, l, r = line.replace("DATA:", "").split(",")
                except ValueError:
                    pass
        time.sleep(0.1)
    else:
        # Simulation Mode: randomize 4 directions
        f, b, l, r = [str(random.choice([0, 1])) for _ in range(4)]
        time.sleep(2.0)

    # Update Radar Graphic
    radar_view.markdown(generate_car_radar_html(f, b, l, r), unsafe_allow_html=True)
    
    # Update Metrics text underneath
    status_text.header("Live 360° Obstacle Status")
    m_front.metric("Front Sensor", "🔴 Object" if f == "1" else "🟢 Clear")
    m_back.metric("Back Sensor", "🔴 Object" if b == "1" else "🟢 Clear")
    m_left.metric("Left Sensor", "🔴 Object" if l == "1" else "🟢 Clear")
    m_right.metric("Right Sensor", "🔴 Object" if r == "1" else "🟢 Clear")