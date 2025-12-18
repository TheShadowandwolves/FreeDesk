# Macro Pad Prototype

This repository contains a minimal prototype to connect an Arduino-based macro-pad to a web UI via a Python WebSocket server.

Structure:
- `arduino/` - Arduino sketch `macro_pad.ino`
- `server/` - Python FastAPI WebSocket server
- `web/` - Web UI (HTML/CSS/JS)

Quick start (server):
1. Install Python 3.11+ and create a venv
   python -m venv .venv
   .venv\Scripts\activate
2. Install dependencies
   pip install -r server/requirements.txt
3. Set the serial port (Windows example):
   set MACROPAD_SERIAL_PORT=COM3
4. Run the server
   uvicorn server.server:app --reload --port 8000
5. Open http://localhost:8000/ in your browser

Notes:
- Update pins, I2C addresses and serial COM port to match your hardware.
- The Arduino sketch sends JSON-formatted input events and accepts display update JSON commands.
- This is a prototype; feel free to ask for improvements: e.g., reliable display buffering, binary protocol, image upload, or persistence.
