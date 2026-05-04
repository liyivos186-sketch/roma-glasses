# Testing Guide

## Backend Testing

### Unit Tests

Create `backend/tests/test_api.py`:

```python
import pytest
from fastapi.testclient import TestClient
from app.main import app

client = TestClient(app)

def test_health_check():
    response = client.get("/health")
    assert response.status_code == 200
    assert response.json()["status"] == "healthy"

def test_register_device():
    response = client.post(
        "/api/v1/devices/register",
        headers={
            "X-Device-ID": "test-device",
            "X-API-Key": "test-key"
        }
    )
    assert response.status_code == 200
    assert response.json()["device_id"] == "test-device"

def test_upload_image():
    with open("test_image.jpg", "rb") as f:
        response = client.post(
            "/api/v1/devices/upload/image",
            headers={
                "X-Device-ID": "test-device",
                "X-API-Key": "test-key"
            },
            content=f.read()
        )
    assert response.status_code == 200
    assert "event_id" in response.json()

def test_list_events():
    response = client.get("/api/v1/events")
    assert response.status_code == 200
    assert "events" in response.json()

def test_telemetry():
    response = client.post(
        "/api/v1/devices/telemetry",
        headers={
            "X-Device-ID": "test-device",
            "X-API-Key": "test-key"
        },
        json={
            "battery_voltage": 3.8,
            "battery_percent": 75,
            "rssi": -65,
            "temperature": 32.0
        }
    )
    assert response.status_code == 200
```

Run tests:
```bash
pip install pytest httpx
pytest tests/
```

### Integration Tests

Test the full capture-to-response flow:

```python
def test_full_capture_flow():
    # 1. Register device
    client.post("/api/v1/devices/register", 
                headers={"X-Device-ID": "test", "X-API-Key": "key"})
    
    # 2. Upload image
    img_response = client.post("/api/v1/devices/upload/image",
                               headers={"X-Device-ID": "test"},
                               content=b"fake_jpeg_data")
    event_id = img_response.json()["event_id"]
    
    # 3. Upload audio
    client.post("/api/v1/devices/upload/audio",
                headers={"X-Device-ID": "test"},
                content=b"fake_audio_data")
    
    # 4. Check for response (may need to wait for processing)
    import time
    time.sleep(2)
    
    response = client.get("/api/v1/devices/response",
                          headers={"X-Device-ID": "test"})
    # Should return no_response in MVP (stubs don't queue responses)
    assert response.status_code == 200
```

### API Load Testing

Using `locust`:

```bash
pip install locust
```

Create `locustfile.py`:
```python
from locust import HttpUser, task

class GlassesUser(HttpUser):
    @task(3)
    def upload_image(self):
        self.client.post(
            "/api/v1/devices/upload/image",
            headers={"X-Device-ID": "load-test"},
            data=b"test"
        )
    
    @task(1)
    def check_response(self):
        self.client.get(
            "/api/v1/devices/response",
            headers={"X-Device-ID": "load-test"}
        )
```

Run:
```bash
locust -f locustfile.py --host=http://localhost:8080
```

---

## Firmware Testing

### Hardware Tests

1. **Camera Test**
```cpp
void testCamera() {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) {
        Serial.printf("Camera OK: %zu bytes\n", fb->len);
        esp_camera_fb_return(fb);
    } else {
        Serial.println("Camera FAILED");
    }
}
```

2. **Microphone Test**
```cpp
void testMicrophone() {
    int16_t buffer[256];
    size_t bytes_read;
    i2s_read(I2S_PORT, buffer, sizeof(buffer), &bytes_read, 100);
    Serial.printf("Mic OK: %zu bytes\n", bytes_read);
}
```

3. **Audio Output Test**
```cpp
void testAudioOutput() {
    // Generate sine wave
    const int samples = 256;
    int16_t buffer[samples];
    for (int i = 0; i < samples; i++) {
        buffer[i] = (int16_t)(32767 * sin(2 * PI * 440 * i / 16000));
    }
    size_t written;
    i2s_write(I2S_OUT_PORT, buffer, sizeof(buffer), &written, 100);
    Serial.printf("Audio out OK: %zu bytes\n", written);
}
```

4. **Wi-Fi Test**
```cpp
void testWiFi() {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    int retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < 20) {
        delay(500);
        retries++;
    }
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("WiFi OK: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("WiFi FAILED");
    }
}
```

### Manual Testing Checklist

- [ ] Power on, LED indicates boot
- [ ] Wi-Fi connects within 10 seconds
- [ ] Privacy LED turns on during capture
- [ ] Button press triggers capture
- [ ] Image upload succeeds
- [ ] Audio upload succeeds
- [ ] Telemetry sends every 30 seconds
- [ ] Battery voltage reads correctly
- [ ] Audio playback works
- [ ] Deep sleep activates after timeout

---

## End-to-End Testing

### Full System Test

1. Start backend server
2. Flash firmware to glasses
3. Press capture button
4. Verify in dashboard:
   - Event appears in list
   - Image is stored
   - Audio is stored
   - Analysis completes

### Test Script

```bash
#!/bin/bash
# test_e2e.sh

echo "Starting e2e test..."

# 1. Start backend
cd backend/app
uvicorn main:app --port 8080 &
BACKEND_PID=$!
sleep 2

# 2. Check health
curl http://localhost:8080/health || exit 1

# 3. Register device
curl -X POST http://localhost:8080/api/v1/devices/register \
  -H "X-Device-ID: e2e-test" \
  -H "X-API-Key: test"

# 4. Upload test image
curl -X POST http://localhost:8080/api/v1/devices/upload/image \
  -H "X-Device-ID: e2e-test" \
  -H "X-API-Key: test" \
  --data-binary @test_image.jpg

# 5. List events
curl http://localhost:8080/api/v1/events

# Cleanup
kill $BACKEND_PID
echo "E2E test complete"
```

---

## Performance Testing

### Memory Usage

Check ESP32-S3 memory:
```cpp
void printMemory() {
    Serial.printf("Free heap: %zu\n", ESP.getFreeHeap());
    Serial.printf("Free PSRAM: %zu\n", ESP.getFreePsram());
}
```

### Latency Measurement

Add timing to backend:
```python
import time

async def process_audio_async(event_id, audio_data, sample_rate):
    start = time.time()
    # ... processing
    elapsed = time.time() - start
    print(f"Processing took {elapsed:.2f}s")
```

Target latencies:
- STT: < 1 second
- Vision: < 2 seconds
- LLM: < 2 seconds
- TTS: < 1 second
- Total: < 5 seconds

---

## CI/CD Testing

### GitHub Actions

Create `.github/workflows/test.yml`:

```yaml
name: Tests

on: [push, pull_request]

jobs:
  backend-test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      - uses: actions/setup-python@v4
        with:
          python-version: '3.11'
      - run: pip install -r backend/requirements.txt pytest
      - run: pytest backend/tests/
  
  firmware-build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      - uses: actions/cache@v3
        with:
          path: |
            ~/.platformio
          key: ${{ runner.os }}-platformio
      - run: pip install platformio
      - run: cd firmware/esp32-s3-glasses && pio run
```
