# AI Glasses MVP

A complete software stack for AI-powered glasses that function as a Wi-Fi sensor bridge to an edge/cloud AI system.

## Overview

This project implements the **Ambient Cognitive Agent** vision from `plan.txt` targeting the **Rev C hardware** specified in `rev_c_complete_hardware_spec.md`.

### Architecture Summary

```
┌─────────────────┐     HTTPS/Wi-Fi     ┌─────────────────┐
│   ESP32-S3      │ ──────────────────► │  Backend Server │
│   Glasses       │                     │  (FastAPI)      │
│                 │                     │                 │
│ - Camera        │                     │ - STT Service   │
│ - I2S Mics      │                     │ - Vision API    │
│ - IMU           │                     │ - LLM Response  │
│ - Audio Out     │ ◄────────────────── │ - TTS Engine    │
│ - Privacy LED   │   Audio Response    │ - Memory DB     │
└─────────────────┘                     └────────┬────────┘
                                                 │
                                                 ▼
                                        ┌─────────────────┐
                                        │   Dashboard     │
                                        │   (Web UI)      │
                                        └─────────────────┘
```

## Repository Structure

```
/
├── firmware/esp32-s3-glasses/   # ESP32-S3 firmware (PlatformIO)
│   ├── src/main.cpp             # Main firmware code
│   ├── include/hardware_config.h # Configurable pin assignments
│   └── platformio.ini           # Build configuration
├── backend/
│   ├── app/
│   │   ├── main.py              # FastAPI application
│   │   ├── db/database.py       # SQLite database layer
│   │   ├── models/              # Data models
│   │   └── services/            # AI service stubs
│   └── requirements.txt         # Python dependencies
├── dashboard/public/
│   └── index.html               # Web dashboard (static)
├── docs/
│   └── ARCHITECTURE.md          # Detailed architecture
├── .env.example                 # Environment template
└── README.md                    # This file
```

## Quick Start

### Prerequisites

- **Firmware**: PlatformIO Core, ESP32-S3 board support
- **Backend**: Python 3.9+
- **Dashboard**: Any modern web browser

### Backend Setup

1. Create virtual environment:
```bash
cd backend
python -m venv venv
source venv/bin/activate  # Linux/Mac
# or: venv\Scripts\activate  # Windows
```

2. Install dependencies:
```bash
pip install fastapi uvicorn aiosqlite python-multipart
```

3. Run the server:
```bash
cd app
uvicorn main:app --host 0.0.0.0 --port 8080 --reload
```

4. Access dashboard at: http://localhost:8080

### Firmware Setup

1. Install PlatformIO:
```bash
pip install platformio
```

2. Configure hardware pins in `firmware/esp32-s3-glasses/include/hardware_config.h`:
```c
#define WIFI_SSID "YourNetwork"
#define WIFI_PASSWORD "YourPassword"
#define BACKEND_HOST "192.168.1.100"
// ... adjust pin assignments as needed
```

3. Build and flash:
```bash
cd firmware/esp32-s3-glasses
pio run -t upload
pio device monitor
```

## API Documentation

### Device Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/v1/devices/register` | POST | Register a new device |
| `/api/v1/devices/upload/image` | POST | Upload captured image |
| `/api/v1/devices/upload/audio` | POST | Upload captured audio |
| `/api/v1/devices/telemetry` | POST | Send device telemetry |
| `/api/v1/devices/response` | GET | Poll for audio response |

### Dashboard Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/v1/events` | GET | List recent events |
| `/api/v1/events/{id}` | GET/DELETE | Get/delete event |
| `/api/v1/devices` | GET | List devices |
| `/api/v1/memories` | GET | List memories |
| `/api/v1/settings/retention` | GET/PUT | Manage retention |

## Hardware Configuration

The firmware uses configurable pins in `hardware_config.h`. Default assignments for Rev C:

| Component | Pin | Notes |
|-----------|-----|-------|
| Camera PCLK | GPIO40 | Pixel clock |
| Camera VSYNC | GPIO41 | Vertical sync |
| Camera D[0-7] | GPIO13-15,17-18,47-48 | Data lines |
| I2S Mic SD | GPIO3 | Serial data |
| I2S Mic WS | GPIO46 | Word select |
| I2S Mic SCK | GPIO45 | Serial clock |
| I2S Out BCK | GPIO5 | Bit clock |
| I2S Out WS | GPIO6 | Word select |
| I2S Out DATA | GPIO7 | Audio data |
| IMU I2C SDA | GPIO1 | Data |
| IMU I2C SCL | GPIO2 | Clock |
| Capture Button | GPIO0 | Active low |
| Privacy LED | GPIO4 | Recording indicator |
| Battery ADC | GPIO10 | Voltage sensing |

## Testing

### Backend Tests

```bash
# Test health endpoint
curl http://localhost:8080/health

# Register a device
curl -X POST http://localhost:8080/api/v1/devices/register \
  -H "X-Device-ID: test-device" \
  -H "X-API-Key: test-key"

# Upload test image
curl -X POST http://localhost:8080/api/v1/devices/upload/image \
  -H "X-Device-ID: test-device" \
  -H "X-API-Key: test-key" \
  --data-binary @test.jpg
```

### Firmware Tests

1. Open serial monitor: `pio device monitor`
2. Press capture button
3. Verify upload messages appear
4. Check backend receives data

## Limitations (MVP)

1. **AI Services**: Uses stub implementations. Production requires:
   - Whisper or similar for speech-to-text
   - CLIP/YOLO/GPT-4V for vision
   - GPT-4/Claude for response generation
   - Piper/ElevenLabs for TTS

2. **Security**: HTTP by default. Enable HTTPS for production.

3. **Battery**: Event-based capture only. Continuous streaming drains battery quickly.

4. **Latency**: Response time depends on network and AI service speed (~2-5 seconds typical).

## Future Upgrades

1. **Production AI Integration**: Replace stubs with actual AI services
2. **PostgreSQL Support**: For multi-device deployments
3. **Vector Database**: For semantic memory search (Pinecone/pgvector)
4. **WebSocket Support**: For real-time push responses
5. **OTA Updates**: Remote firmware updates
6. **Continuous Audio**: Voice activity detection and streaming
7. **Face Recognition**: Known person identification
8. **Edge Deployment**: Run backend on local Raspberry Pi

## Security Considerations

1. Change default API keys before deployment
2. Enable HTTPS in production (`BACKEND_USE_HTTPS = true`)
3. Implement proper authentication for dashboard
4. Review privacy LED behavior (should be hardware-tied)
5. Configure appropriate data retention policies

## License

MIT License - See LICENSE file for details.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

---

Built according to the vision in `plan.txt` and hardware target in `rev_c_complete_hardware_spec.md`.
