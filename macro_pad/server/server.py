import asyncio
import json
import threading
from contextlib import asynccontextmanager
from fastapi import FastAPI, WebSocket, WebSocketDisconnect, UploadFile, File, HTTPException
from fastapi.responses import HTMLResponse
from fastapi.staticfiles import StaticFiles
from fastapi.middleware.cors import CORSMiddleware
from pathlib import Path
import shutil
import serial as serial_lib
import os
import convertImage

@asynccontextmanager
async def lifespan(app: FastAPI):
    # start serial reader thread
    start_serial_reader()
    yield

app = FastAPI(lifespan=lifespan)
BASE_DIR = Path(__file__).resolve().parent
WEB_DIR = (BASE_DIR / ".." / "web").resolve()
UPLOAD_DIR = (BASE_DIR / ".." / "web" / "images" / "upload").resolve()
KEYBIND_DIR = (BASE_DIR / ".." / "web" / "keybinds").resolve()
UPLOAD_DIR.mkdir(parents=True, exist_ok=True)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["http://127.0.0.1:5501", "http://localhost:5501"],
    allow_methods=["*"],
    allow_headers=["*"],
)



# Simple manager for WebSocket clients
class ConnectionManager:
    def __init__(self):
        self.active_connections: list[WebSocket] = []
        self.loop = asyncio.get_event_loop()

    async def connect(self, websocket: WebSocket):
        await websocket.accept()
        self.active_connections.append(websocket)

    def disconnect(self, websocket: WebSocket):
        self.active_connections.remove(websocket)

    async def broadcast(self, message: str):
        to_remove = []
        for conn in list(self.active_connections):
            try:
                await conn.send_text(message)
            except Exception:
                to_remove.append(conn)
        for r in to_remove:
            if r in self.active_connections:
                self.active_connections.remove(r)

manager = ConnectionManager()

# Serial port (set via environment var or edit here)
SERIAL_PORT = os.getenv('MACROPAD_SERIAL_PORT', 'COM3')  # on Windows change COM3 as needed
BAUD = int(os.getenv('MACROPAD_BAUD', '115200'))

ser = None

def start_serial_reader():
    global ser
    try:
        ser = serial_lib.Serial(SERIAL_PORT, BAUD, timeout=1)
        print(f"Opened serial port {SERIAL_PORT} @ {BAUD}")
    except Exception as e:
        print(f"Could not open serial port {SERIAL_PORT}: {e}")
        return

    def run():
        while True:
            try:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if not line:
                    continue
                print("<- SERIAL:", line)
                # forward to websocket clients
                asyncio.run_coroutine_threadsafe(manager.broadcast(line), manager.loop)
            except Exception as e:
                print("Serial reader exception:", e)
                break

    t = threading.Thread(target=run, daemon=True)
    t.start()

@app.post("/api/keybinds/{id}")
async def set_keybind(id: int, keybind: dict):
    print(f"Setting keybind for id {id}: {keybind}")
    keybind_path = KEYBIND_DIR / f"keybind_{id}.json"
    try:
        with open(keybind_path, "w") as f:
            json.dump(keybind, f, indent=4)
        return {"ok": True}
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Failed to save keybind: {e}") from e

@app.websocket("/ws")
async def websocket_endpoint(websocket: WebSocket):
    await manager.connect(websocket)
    try:
        while True:
            data = await websocket.receive_text()
            # forward client message to serial
            print("-> WS:", data)
            try:
                if ser and ser.is_open:
                    ser.write((data + "\n").encode('utf-8'))
                else:
                    print("Serial port not open; cannot forward to device.")
            except Exception as e:
                print("Error writing to serial:", e)
    except WebSocketDisconnect:
        manager.disconnect(websocket)
    except Exception as e:
        print("WebSocket error:", e)
        manager.disconnect(websocket)

@app.post("/api/images/upload/{display_id}")
async def upload_image(display_id: int, image: UploadFile = File(...)):
    if not image.content_type.startswith("image/"):
        raise HTTPException(status_code=400, detail="Only images allowed")

    ext = Path(image.filename).suffix or ".png"
    filename = f"display_{display_id}{ext}"
    save_path = UPLOAD_DIR / filename

    with open(save_path, "wb") as f:
        shutil.copyfileobj(image.file, f)
    # Convert to bitmap

    if not convertImage.convert_image_to_bitmap(str(save_path)):
        raise HTTPException(status_code=500, detail="Failed to convert image to bitmap")

    return {"ok": True, "url": f"/images/upload/{filename}"}






# Serve uploaded images (so <img src="/images/upload/..."> works)
app.mount("/images/upload", StaticFiles(directory=str(UPLOAD_DIR)), name="uploaded_images")
# Mount root static files last so it doesn't intercept API/WebSocket routes
app.mount("/", StaticFiles(directory=str(WEB_DIR), html=True), name="web")
# Mount keybinds directory
app.mount("/keybinds", StaticFiles(directory=str(KEYBIND_DIR)), name="keybinds")


if __name__ == "__main__":
    import uvicorn
    uvicorn.run("server:app", host="0.0.0.0", port=8000, reload=False)
