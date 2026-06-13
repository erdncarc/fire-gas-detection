import paho.mqtt.client as mqtt
import asyncio
import json
import time

from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from contextlib import asynccontextmanager

MQTT_BROKER = "broker.emqx.io"
MQTT_PORT = 1883
MQTT_TOPIC = "early-fire-warning-and-gas-detection-system/sensor-data"

class State:
    latest: dict | None = None
    clients: set[WebSocket] = set()
    loop: asyncio.AbstractEventLoop | None = None

state = State()

async def broadcast(message: dict) -> None:
    dead = []
    for ws in list(state.clients):
        try:
            await ws.send_json(message)
        except Exception:
            dead.append(ws)
    for ws in dead:
        state.clients.discard(ws)

def schedule_broadcast(message: dict) -> None:
    if state.loop and state.loop.is_running():
        asyncio.run_coroutine_threadsafe(broadcast(message), state.loop)

def on_connect(client, userdata, flags, rc, properties=None):
    if rc == 0:
        client.subscribe(MQTT_TOPIC)

def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode("utf-8"))
    except Exception:
        return

    state.latest = payload
    schedule_broadcast(payload)

@asynccontextmanager
async def lifespan(app: FastAPI):
    state.loop = asyncio.get_running_loop()

    client = mqtt.Client(
        mqtt.CallbackAPIVersion.VERSION2,
        client_id=f"efwgds-backend-{int(time.time())}",
    )
    client.on_connect = on_connect
    client.on_message = on_message

    try:
        client.connect_async(MQTT_BROKER, MQTT_PORT, keepalive=60)
        client.loop_start()
    except Exception:
        pass

    try:
        yield
    finally:
        client.loop_stop()
        client.disconnect()

app = FastAPI(title="EFWGDS Backend", lifespan=lifespan)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

@app.get("/")
async def root():
    return {"service": "efwgds-backend", "status": "ok"}

@app.websocket("/ws")
async def websocket_endpoint(ws: WebSocket):
    await ws.accept()
    state.clients.add(ws)
    try:
        if state.latest:
            await ws.send_json(state.latest)
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        pass
    finally:
        state.clients.discard(ws)
