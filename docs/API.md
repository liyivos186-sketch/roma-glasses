# API Documentation

## Base URL

```
http://localhost:8080
```

## Authentication

All device endpoints require these headers:
- `X-Device-ID`: Unique device identifier
- `X-API-Key`: Device authentication key

---

## Device Endpoints

### Register Device

Register a new glasses device.

**Endpoint:** `POST /api/v1/devices/register`

**Headers:**
```
X-Device-ID: glasses-001
X-API-Key: your-api-key
```

**Response:**
```json
{
  "status": "registered",
  "device_id": "glasses-001"
}
```

---

### Upload Image

Upload a captured image from the glasses camera.

**Endpoint:** `POST /api/v1/devices/upload/image`

**Headers:**
```
X-Device-ID: glasses-001
X-API-Key: your-api-key
Content-Type: image/jpeg
```

**Body:** Raw JPEG image bytes

**Response:**
```json
{
  "status": "received",
  "event_id": "evt_abc123",
  "message": "Image queued for processing"
}
```

---

### Upload Audio

Upload captured audio from the I2S microphones.

**Endpoint:** `POST /api/v1/devices/upload/audio`

**Headers:**
```
X-Device-ID: glasses-001
X-API-Key: your-api-key
X-Sample-Rate: 16000
X-Bits-Per-Sample: 16
Content-Type: audio/pcm
```

**Body:** Raw PCM audio data (16-bit, mono)

**Response:**
```json
{
  "status": "received",
  "event_id": "evt_def456",
  "message": "Audio queued for processing"
}
```

---

### Send Telemetry

Send device status and sensor readings.

**Endpoint:** `POST /api/v1/devices/telemetry`

**Headers:**
```
X-Device-ID: glasses-001
X-API-Key: your-api-key
Content-Type: application/json
```

**Body:**
```json
{
  "battery_voltage": 3.85,
  "battery_percent": 75,
  "rssi": -65,
  "temperature": 32.5,
  "is_recording": true,
  "wifi_connected": true,
  "uptime_ms": 1234567
}
```

**Response:**
```json
{
  "status": "received"
}
```

---

### Poll for Response

Check for pending audio response to play back.

**Endpoint:** `GET /api/v1/devices/response`

**Headers:**
```
X-Device-ID: glasses-001
X-API-Key: your-api-key
```

**Response (if available):**
- Content-Type: `audio/pcm`
- X-Response-Text: The text of the response
- X-Event-ID: Associated event ID
- Body: Raw PCM audio data

**Response (if not ready):**
```json
{
  "status": "no_response"
}
```

---

## Dashboard Endpoints

### List Events

Get recent capture events.

**Endpoint:** `GET /api/v1/events?limit=50&offset=0`

**Response:**
```json
{
  "events": [
    {
      "id": 1,
      "event_id": "evt_abc123",
      "device_id": "glasses-001",
      "event_type": "image_capture",
      "image_path": "./uploads/abc123.jpg",
      "created_at": "2024-01-15T10:30:00Z",
      "analysis_json": "{\"vision\": {...}}"
    }
  ]
}
```

---

### Get Event

Get details of a specific event.

**Endpoint:** `GET /api/v1/events/{event_id}`

**Response:**
```json
{
  "id": 1,
  "event_id": "evt_abc123",
  "device_id": "glasses-001",
  "event_type": "combined_capture",
  "image_path": "./uploads/abc123.jpg",
  "audio_path": "./uploads/def456.pcm",
  "analysis_json": {
    "transcript": "Hello, how are you?",
    "vision": {"description": "..."},
    "response_text": "I'm doing well!"
  },
  "created_at": "2024-01-15T10:30:00Z",
  "processed_at": "2024-01-15T10:30:05Z"
}
```

---

### Delete Event

Delete an event and associated data.

**Endpoint:** `DELETE /api/v1/events/{event_id}`

**Response:**
```json
{
  "status": "deleted"
}
```

---

### List Devices

Get all registered devices.

**Endpoint:** `GET /api/v1/devices`

**Response:**
```json
{
  "devices": [
    {
      "id": 1,
      "device_id": "glasses-001",
      "registered_at": "2024-01-01T00:00:00Z",
      "last_seen": "2024-01-15T10:30:00Z",
      "is_active": true
    }
  ]
}
```

---

### List Memories

Get stored memories.

**Endpoint:** `GET /api/v1/memories?limit=50`

**Response:**
```json
{
  "memories": [
    {
      "memory_id": "mem_xyz789",
      "memory_type": "conversation",
      "content_json": {
        "transcript": "...",
        "response": "..."
      },
      "created_at": "2024-01-15T10:30:00Z"
    }
  ]
}
```

---

### Delete Memory

Soft-delete a memory.

**Endpoint:** `DELETE /api/v1/memories/{memory_id}`

**Response:**
```json
{
  "status": "deleted"
}
```

---

### Get Retention Settings

Get current data retention configuration.

**Endpoint:** `GET /api/v1/settings/retention`

**Response:**
```json
{
  "retention_days": {"value": 30},
  "max_storage_gb": {"value": 10},
  "auto_delete_enabled": {"value": true},
  "privacy_mode": {"value": false}
}
```

---

### Update Retention Settings

Update data retention configuration.

**Endpoint:** `PUT /api/v1/settings/retention`

**Body:**
```json
{
  "retention_days": {"value": 60},
  "max_storage_gb": {"value": 20},
  "auto_delete_enabled": {"value": true},
  "privacy_mode": {"value": false}
}
```

**Response:**
```json
{
  "status": "updated"
}
```

---

## Health Check

**Endpoint:** `GET /health`

**Response:**
```json
{
  "status": "healthy",
  "timestamp": "2024-01-15T10:30:00Z"
}
```
