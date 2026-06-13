<div align="center">

# 🔥 Early Fire Warning and Gas Detection System

### An Edge-Intelligent IoT Platform for Real-Time Fire-Risk Monitoring

*sense the spark before it becomes a fire*

![ESP32](https://img.shields.io/badge/ESP32-Arduino-e7352c?logo=espressif&logoColor=white)
![MQTT](https://img.shields.io/badge/MQTT-EMQX-5c46eb)
![FastAPI](https://img.shields.io/badge/FastAPI-009688?logo=fastapi&logoColor=white)
![React](https://img.shields.io/badge/React-Vite-61dafb?logo=react&logoColor=black)
![Wokwi](https://img.shields.io/badge/Simulated_on-Wokwi-ff7a00)

</div>

---

## Overview

Conventional smoke alarms react only once smoke has reached the sensing chamber — often when a fire is already established. This project takes a **proactive, multi-parameter** approach: it continuously monitors **temperature**, **humidity**, and **combustible-gas concentration**, and raises alerts the moment those signals cross safety thresholds — locally on the device *and* remotely on a live web dashboard.

The intuition is that single signals can mislead (a hot day, a steamy kitchen, a brief gas spike), but when two move together the probability of a real fire rises sharply. That logic runs as a rule-based evaluator **on the microcontroller itself**, so the local LED and buzzer fire even if the network is down. The system was developed and tested entirely in the **Wokwi** simulator.

---

## Architecture

Four loosely coupled, event-driven layers — any one can be swapped without touching the others.

```text
   Sensors             ESP32 (Arduino)              MQTT broker          FastAPI backend         React dashboard
  ┌────────┐        ┌───────────────────┐          ┌────────────┐        ┌──────────────┐        ┌───────────────┐
  │ DHT22  │──────▶│ read every 2 s    │          │ broker.    │        │ paho-mqtt    │        │ live metric   │
  │ Gas    │        │ evaluate risk     │ ─MQTT─▶ │ emqx.io    │ ─────▶ │ subscribe +  │ ─WS─▶ │ cards +       │
  └────────┘        │ LCD · LED · buzzer│  JSON    │ (pub/sub)  │        │ broadcast    │        │ status banner │
                    └───────────────────┘          └────────────┘        └──────────────┘        └───────────────┘
                              │
                              └─▶ local alarm (LED + buzzer) — independent of the network
```

The ESP32 publishes a JSON reading every two seconds. The backend is a **thin forwarder**: it caches the latest reading and pushes each one to all connected dashboards over WebSocket. Because the risk decision is made on the device and shipped inside the payload, the dashboard and the device can never disagree about the current state.

---

## Features

- **Multi-parameter sensing** — temperature, humidity, and combustible gas, sampled every 2 seconds.
- **On-device risk logic** — a priority-ordered rule evaluator drives the local LED and buzzer with zero network dependency.
- **Local + remote alerts** — 20×4 LCD, LED, and buzzer on the device; a live, colour-coded dashboard in the browser.
- **Real-time, no polling** — MQTT pub/sub to the device, WebSocket push to the browser; end-to-end latency under a second.
- **Auto-reconnect** — both the firmware (MQTT) and the dashboard (WebSocket) recover from drops transparently.

---

## Hardware

| Component | Pin / Bus | Role |
|-----------|-----------|------|
| ESP32 DevKit v1 | — | Central controller with Wi-Fi |
| DHT22 | GPIO 19 | Air temperature (°C) & relative humidity (%) |
| Gas sensor (analog) | GPIO 34 (ADC) | Combustible-gas level, raw 0–4095 |
| Alert LED | GPIO 5 | Silent visual alert |
| Buzzer | GPIO 18 | Audible alarm at 1 kHz |
| LCD 20×4 (I²C) | SDA 23 · SCL 22 (0x27) | On-device readout of all values + status |

---

## Risk Logic

Evaluated on the ESP32, danger conditions checked first, then warnings, falling back to `SAFE`. Combined `TEMP+GAS` states are matched before single-signal states at the same severity.

| Status | Condition | Local response |
|--------|-----------|----------------|
| `TEMP+GAS DANGER` | temp ≥ 35 °C **and** gas ≥ 3000 | LED + buzzer (1 kHz) |
| `TEMP DANGER` | temp ≥ 35 °C | LED + buzzer |
| `GAS DANGER` | gas ≥ 3000 | LED + buzzer |
| `TEMP+GAS WARNING` | temp ≥ 30 °C **and** gas ≥ 2000 | LED only |
| `TEMP WARNING` | temp ≥ 30 °C | LED only |
| `GAS WARNING` | gas ≥ 2000 | LED only |
| `SAFE` | below all warning thresholds | none |

The buzzer is reserved for danger states; warnings light the LED but stay silent, so an audible alarm always means action is genuinely required.

---

## Tech Stack

| Layer | Technology |
|-------|------------|
| Firmware | ESP32, Arduino (C/C++) — PubSubClient, DHTesp, LiquidCrystal_I2C |
| Communication | MQTT over TCP (public broker `broker.emqx.io`) |
| Backend | Python, FastAPI, paho-mqtt, WebSocket |
| Frontend | React, Vite (native browser WebSocket) |
| Tooling | Wokwi simulator, Visual Studio Code |

---

## Repository Structure

```text
fire-gas-detection/
├── firmware/                 # ESP32 (Wokwi)
│   ├── sketch.ino            # Sensors, risk logic, LCD/LED/buzzer, MQTT publish
│   ├── diagram.json          # Wokwi wiring
│   └── libraries.txt         # Wokwi library list
│
├── backend/                  # FastAPI: MQTT → WebSocket bridge
│   ├── main.py
│   └── requirements.txt
│
└── frontend/                 # React + Vite dashboard
    ├── index.html
    ├── package.json
    ├── vite.config.js
    └── src/
        ├── main.jsx
        ├── App.jsx
        ├── App.css
        └── index.css
```

---

## Getting Started

### 1. Firmware (Wokwi)

Open the `firmware/` folder in [Wokwi](https://wokwi.com) (or VS Code with the Wokwi extension) and start the simulation. The ESP32 connects to the `Wokwi-GUEST` network and publishes to `broker.emqx.io` on the topic `early-fire-warning-and-gas-detection-system/sensor-data`. Drag the DHT22 and gas-sensor sliders to cross the warning/danger thresholds.

### 2. Backend

```bash
cd backend
python -m venv .venv
source .venv/bin/activate 
pip install -r requirements.txt
uvicorn main:app --host 0.0.0.0 --port 8000 --reload
```

### 3. Frontend

```bash
cd frontend
npm install
npm run dev
```

Open `http://localhost:5173`. By default the dashboard connects to `ws://<host>:8000/ws`; override it with the `VITE_WS_URL` environment variable to point at a deployed backend.

---

## Data Contract

A single JSON schema flows end to end — produced by the firmware, forwarded by the backend, consumed by the dashboard:

```json
{ "temperature": 31.0, "humidity": 61.0, "gas": 1967, "status": "TEMP WARNING" }
```

---

## Future Work

- **Persistence** — a time-series database (e.g. InfluxDB) for historical trends and threshold tuning.
- **Out-of-band alerts** — a Telegram or e-mail notifier for users not watching the dashboard.
- **Smarter risk** — replace or augment the rule evaluator with a small ML model that reacts to trends, not just instantaneous thresholds.
- **Real deployment** — physical hardware with a battery, enclosure, and a self-hosted MQTT broker over TLS.

---

## Team

Developed at **Hacettepe University, Department of Computer Engineering**, Ankara, Turkey.

| Name | Student ID |
|------|-----------|
| Erdinç Arıcı | 2210356035 |
| Gazi Kağan Soysal | 2210356050 |
