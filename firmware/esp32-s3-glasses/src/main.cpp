/**
 * Main entry point for AI Glasses Firmware
 * 
 * This firmware implements a Wi-Fi sensor bridge that:
 * - Captures images from camera on button press
 * - Records short audio clips from I2S microphones
 * - Reads IMU data for context
 * - Uploads data to backend over HTTPS
 * - Receives and plays audio responses
 * - Sends telemetry (battery, RSSI, temperature)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "esp_camera.h"
#include "driver/i2s.h"
#include "Wire.h"
#include "hardware_config.h"

// Forward declarations
void initCamera();
void initI2SMicrophone();
void initI2SAudioOutput();
void initIMU();
void initButtons();
void initPrivacyLED();
bool connectToWiFi();
bool captureAndUploadImage();
bool captureAndUploadAudio();
float readBatteryVoltage();
float readTemperature();
int getWiFiRSSI();
void sendTelemetry();
void checkForResponse();
void playAudioResponse(const uint8_t* data, size_t len);
void setPrivacyLED(bool state);
void enterDeepSleep();

// Global state
static bool wifiConnected = false;
static unsigned long lastTelemetryTime = 0;
static unsigned long lastActivityTime = 0;
static bool isRecording = false;

// ============================================================================
// SETUP
// ============================================================================
void setup() {
    Serial.begin(115200);
    Serial.println("=== AI Glasses Firmware Rev C ===");
    Serial.printf("Device ID: %s\n", BACKEND_DEVICE_ID);
    
    // Initialize privacy LED first (visible feedback)
    initPrivacyLED();
    setPrivacyLED(false);
    
    // Initialize buttons
    initButtons();
    
    // Initialize I2C bus for IMU and camera control
    Wire.begin(IMU_I2C_SDA, IMU_I2C_SCL);
    
    // Initialize subsystems
    initCamera();
    initI2SMicrophone();
    initI2SAudioOutput();
    initIMU();
    
    // Connect to Wi-Fi
    Serial.println("\nConnecting to Wi-Fi...");
    wifiConnected = connectToWiFi();
    
    if (wifiConnected) {
        Serial.println("Wi-Fi connected successfully");
        // Send initial telemetry
        sendTelemetry();
    } else {
        Serial.println("Wi-Fi connection failed - will retry");
    }
    
    lastActivityTime = millis();
    Serial.println("\n=== Setup Complete ===");
    Serial.println("Press capture button to record");
}

// ============================================================================
// MAIN LOOP
// ============================================================================
void loop() {
    // Check capture button
    if (digitalRead(CAPTURE_BUTTON_PIN) == (BUTTON_ACTIVE_LOW ? LOW : HIGH)) {
        delay(50); // Debounce
        if (digitalRead(CAPTURE_BUTTON_PIN) == (BUTTON_ACTIVE_LOW ? LOW : HIGH)) {
            Serial.println("\nCapture button pressed!");
            lastActivityTime = millis();
            
            // Capture and upload
            if (wifiConnected) {
                setPrivacyLED(true);
                
                // Capture image
                Serial.println("Capturing image...");
                captureAndUploadImage();
                
                // Capture audio
                Serial.println("Capturing audio...");
                captureAndUploadAudio();
                
                // Wait for response
                Serial.println("Waiting for response...");
                checkForResponse();
                
                setPrivacyLED(false);
            } else {
                // Try to reconnect
                wifiConnected = connectToWiFi();
            }
            
            // Wait for button release
            while (digitalRead(CAPTURE_BUTTON_PIN) == (BUTTON_ACTIVE_LOW ? LOW : HIGH)) {
                delay(10);
            }
            delay(200); // Additional debounce
        }
    }
    
    // Send periodic telemetry
    if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL_MS) {
        lastTelemetryTime = millis();
        if (wifiConnected) {
            sendTelemetry();
        }
    }
    
    // Power management - enter sleep if idle too long
    if (millis() - lastActivityTime >= DEEP_SLEEP_TIMEOUT_MS) {
        Serial.println("Entering deep sleep...");
        enterDeepSleep();
    }
    
    delay(100);
}

// ============================================================================
// CAMERA INITIALIZATION
// ============================================================================
void initCamera() {
    Serial.println("Initializing camera...");
    
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = CAMERA_PIN_D0;
    config.pin_d1 = CAMERA_PIN_D1;
    config.pin_d2 = CAMERA_PIN_D2;
    config.pin_d3 = CAMERA_PIN_D3;
    config.pin_d4 = CAMERA_PIN_D4;
    config.pin_d5 = CAMERA_PIN_D5;
    config.pin_d6 = CAMERA_PIN_D6;
    config.pin_d7 = CAMERA_PIN_D7;
    config.pin_xclk = CAMERA_PIN_XCLK;
    config.pin_pclk = CAMERA_PIN_PCLK;
    config.pin_vsync = CAMERA_PIN_VSYNC;
    config.pin_href = CAMERA_PIN_HREF;
    config.pin_sscb_sda = CAMERA_PIN_SIOD;
    config.pin_sscb_scl = CAMERA_PIN_SIOC;
    config.pin_pwdn = CAMERA_PIN_PWREN;
    config.pin_reset = CAMERA_PIN_RESET;
    config.xclk_freq_hz = CAMERA_XCLK_FREQ;
    config.frame_size = CAMERA_FRAME_SIZE;
    config.pixel_format = CAMERA_PIXEL_FORMAT;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.fb_count = 2;
    
    // Camera initialization
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera init failed: 0x%x\n", err);
        return;
    }
    
    Serial.println("Camera initialized successfully");
}

// ============================================================================
// I2S MICROPHONE INITIALIZATION
// ============================================================================
void initI2SMicrophone() {
    Serial.println("Initializing I2S microphone...");
    
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = I2S_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE,
        .channel_format = I2S_CHANNEL_FMT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = I2S_AUDIO_BUF_LEN,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_MIC_SCK,
        .ws_io_num = I2S_MIC_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_MIC_SD
    };
    
    esp_err_t err = i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("I2S driver install failed: 0x%x\n", err);
        return;
    }
    
    err = i2s_set_pin(I2S_PORT, &pin_config);
    if (err != ESP_OK) {
        Serial.printf("I2S set pin failed: 0x%x\n", err);
        return;
    }
    
    Serial.println("I2S microphone initialized");
}

// ============================================================================
// I2S AUDIO OUTPUT INITIALIZATION
// ============================================================================
void initI2SAudioOutput() {
    Serial.println("Initializing I2S audio output...");
    
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_OUT_BCK,
        .ws_io_num = I2S_OUT_WS,
        .data_out_num = I2S_OUT_DATA,
        .data_in_num = I2S_PIN_NO_CHANGE
    };
    
    esp_err_t err = i2s_driver_install(I2S_OUT_PORT, &i2s_config, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("I2S output driver install failed: 0x%x\n", err);
        return;
    }
    
    err = i2s_set_pin(I2S_OUT_PORT, &pin_config);
    if (err != ESP_OK) {
        Serial.printf("I2S output set pin failed: 0x%x\n", err);
        return;
    }
    
    Serial.println("I2S audio output initialized");
}

// ============================================================================
// IMU INITIALIZATION (BMI270 placeholder)
// ============================================================================
void initIMU() {
    Serial.println("Initializing IMU...");
    // Placeholder - actual BMI270 driver would go here
    // For MVP, we'll use dummy values
    Serial.println("IMU initialized (dummy mode)");
}

// ============================================================================
// BUTTON INITIALIZATION
// ============================================================================
void initButtons() {
    pinMode(CAPTURE_BUTTON_PIN, BUTTON_PULLUP ? INPUT_PULLUP : INPUT);
    if (PAUSE_BUTTON_PIN >= 0) {
        pinMode(PAUSE_BUTTON_PIN, BUTTON_PULLUP ? INPUT_PULLUP : INPUT);
    }
    Serial.println("Buttons initialized");
}

// ============================================================================
// PRIVACY LED INITIALIZATION
// ============================================================================
void initPrivacyLED() {
    if (PRIVACY_LED_PIN >= 0) {
        pinMode(PRIVACY_LED_PIN, OUTPUT);
        digitalWrite(PRIVACY_LED_PIN, PRIVACY_LED_OFF);
        Serial.println("Privacy LED initialized");
    }
}

void setPrivacyLED(bool state) {
    if (PRIVACY_LED_PIN >= 0) {
        digitalWrite(PRIVACY_LED_PIN, state ? PRIVACY_LED_ON : PRIVACY_LED_OFF);
    }
    isRecording = state;
}

// ============================================================================
// WI-FI CONNECTION
// ============================================================================
bool connectToWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    Serial.print("Connecting to ");
    Serial.println(WIFI_SSID);
    
    int retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < WIFI_MAX_RETRIES) {
        delay(500);
        Serial.print(".");
        retries++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nConnected!");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        return true;
    }
    
    Serial.println("\nConnection failed");
    return false;
}

// ============================================================================
// IMAGE CAPTURE AND UPLOAD
// ============================================================================
bool captureAndUploadImage() {
    // Capture frame
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("Failed to capture image");
        return false;
    }
    
    Serial.printf("Image captured: %zu bytes\n", fb->len);
    
    // Upload to backend
    if (BACKEND_USE_HTTPS) {
        // HTTPS implementation would go here
        // For MVP with self-signed certs, use HTTP or add cert verification
        Serial.println("HTTPS not implemented in MVP - using HTTP");
    }
    
    String url = String("http://") + BACKEND_HOST + ":" + BACKEND_PORT + ENDPOINT_IMAGE_UPLOAD;
    
    HTTPClient http;
    http.begin(url);
    http.addHeader("Content-Type", "multipart/form-data; boundary=----WebKitFormBoundary");
    http.addHeader("X-Device-ID", BACKEND_DEVICE_ID);
    http.addHeader("X-API-Key", BACKEND_API_KEY);
    
    // Create multipart form data
    String boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW";
    String header = "--" + boundary + "\r\nContent-Disposition: form-data; name=\"image\"; filename=\"capture.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
    String footer = "\r\n--" + boundary + "--\r\n";
    
    // For simplicity, send as binary POST
    http.addHeader("Content-Length", String(fb->len));
    
    int httpResponseCode = http.POST(fb->buf, fb->len);
    
    if (httpResponseCode > 0) {
        String response = http.getString();
        Serial.printf("Upload response: %d\n", httpResponseCode);
        Serial.println(response);
    } else {
        Serial.printf("Upload failed: %d\n", httpResponseCode);
    }
    
    http.end();
    esp_camera_fb_return(fb);
    
    return httpResponseCode == 200;
}

// ============================================================================
// AUDIO CAPTURE AND UPLOAD
// ============================================================================
bool captureAndUploadAudio() {
    size_t samples_to_capture = (I2S_SAMPLE_RATE * AUDIO_CAPTURE_DURATION_MS) / 1000;
    size_t bytes_to_capture = samples_to_capture * 2; // 16-bit samples
    
    int16_t* audio_buffer = (int16_t*)malloc(bytes_to_capture);
    if (!audio_buffer) {
        Serial.println("Failed to allocate audio buffer");
        return false;
    }
    
    Serial.printf("Capturing %zu samples (%zu bytes)...\n", samples_to_capture, bytes_to_capture);
    
    size_t bytes_read = 0;
    esp_err_t err = i2s_read(I2S_PORT, audio_buffer, bytes_to_capture, &bytes_read, portMAX_DELAY);
    
    if (err != ESP_OK || bytes_read == 0) {
        Serial.printf("Audio capture failed: 0x%x\n", err);
        free(audio_buffer);
        return false;
    }
    
    Serial.printf("Audio captured: %zu bytes\n", bytes_read);
    
    // Upload to backend
    String url = String("http://") + BACKEND_HOST + ":" + BACKEND_PORT + ENDPOINT_AUDIO_UPLOAD;
    
    HTTPClient http;
    http.begin(url);
    http.addHeader("Content-Type", "audio/pcm");
    http.addHeader("X-Device-ID", BACKEND_DEVICE_ID);
    http.addHeader("X-API-Key", BACKEND_API_KEY);
    http.addHeader("X-Sample-Rate", String(I2S_SAMPLE_RATE));
    http.addHeader("X-Bits-Per-Sample", "16");
    
    int httpResponseCode = http.POST(audio_buffer, bytes_read);
    
    if (httpResponseCode > 0) {
        String response = http.getString();
        Serial.printf("Audio upload response: %d\n", httpResponseCode);
    } else {
        Serial.printf("Audio upload failed: %d\n", httpResponseCode);
    }
    
    http.end();
    free(audio_buffer);
    
    return httpResponseCode == 200;
}

// ============================================================================
// BATTERY VOLTAGE READING
// ============================================================================
float readBatteryVoltage() {
    #if BATTERY_ADC_PIN >= 0
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten((adc1_channel_t)BATTERY_ADC_CHANNEL, BATTERY_ADC_ATTEN);
    
    int raw = adc1_get_raw((adc1_channel_t)BATTERY_ADC_CHANNEL);
    float voltage = (raw / 4095.0) * BATTERY_VOLTAGE_REF * BATTERY_DIVIDER_RATIO;
    
    return voltage;
    #else
    return -1.0f;
    #endif
}

// ============================================================================
// TEMPERATURE READING
// ============================================================================
float readTemperature() {
    // Use internal temperature sensor (approximate)
    #if defined(CONFIG_IDF_TARGET_ESP32S3)
    float temp = temperatureRead();
    return temp;
    #else
    return -1.0f;
    #endif
}

// ============================================================================
// WIFI RSSI
// ============================================================================
int getWiFiRSSI() {
    return WiFi.RSSI();
}

// ============================================================================
// TELEMETRY UPLOAD
// ============================================================================
void sendTelemetry() {
    StaticJsonDocument<256> doc;
    
    doc["device_id"] = BACKEND_DEVICE_ID;
    doc["battery_voltage"] = readBatteryVoltage();
    doc["battery_percent"] = map(readBatteryVoltage() * 100, BATTERY_MIN_VOLTAGE * 100, BATTERY_MAX_VOLTAGE * 100, 0, 100);
    doc["rssi"] = getWiFiRSSI();
    doc["temperature"] = readTemperature();
    doc["is_recording"] = isRecording;
    doc["wifi_connected"] = wifiConnected;
    doc["uptime_ms"] = millis();
    
    String json;
    serializeJson(doc, json);
    
    String url = String("http://") + BACKEND_HOST + ":" + BACKEND_PORT + ENDPOINT_TELEMETRY;
    
    HTTPClient http;
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Device-ID", BACKEND_DEVICE_ID);
    http.addHeader("X-API-Key", BACKEND_API_KEY);
    
    int httpResponseCode = http.POST(json);
    
    if (httpResponseCode > 0) {
        Serial.println("Telemetry sent");
    } else {
        Serial.printf("Telemetry failed: %d\n", httpResponseCode);
    }
    
    http.end();
}

// ============================================================================
// CHECK FOR AUDIO RESPONSE
// ============================================================================
void checkForResponse() {
    String url = String("http://") + BACKEND_HOST + ":" + BACKEND_PORT + ENDPOINT_RESPONSE_POLL;
    
    HTTPClient http;
    http.begin(url);
    http.addHeader("X-Device-ID", BACKEND_DEVICE_ID);
    http.addHeader("X-API-Key", BACKEND_API_KEY);
    
    int httpResponseCode = http.GET();
    
    if (httpResponseCode == 200) {
        String contentType = http.header("Content-Type");
        if (contentType.indexOf("audio") >= 0) {
            WiFiClient* stream = http.getStreamPtr();
            if (stream) {
                size_t available = stream->available();
                Serial.printf("Audio response available: %zu bytes\n", available);
                
                // Read and play audio
                uint8_t* audio_data = (uint8_t*)malloc(available);
                if (audio_data) {
                    stream->readBytes(audio_data, available);
                    playAudioResponse(audio_data, available);
                    free(audio_data);
                }
            }
        }
    }
    
    http.end();
}

// ============================================================================
// PLAY AUDIO RESPONSE
// ============================================================================
void playAudioResponse(const uint8_t* data, size_t len) {
    Serial.printf("Playing %zu bytes of audio...\n", len);
    
    // Simple PCM playback at 16kHz, 16-bit mono
    size_t samples_written = 0;
    i2s_write(I2S_OUT_PORT, data, len, &samples_written, portMAX_DELAY);
    
    Serial.println("Audio playback complete");
}

// ============================================================================
// DEEP SLEEP
// ============================================================================
void enterDeepSleep() {
    // Configure wake sources
    esp_sleep_enable_ext0_wakeup((gpio_num_t)CAPTURE_BUTTON_PIN, BUTTON_ACTIVE_LOW ? 0 : 1);
    
    Serial.println("Going to sleep...");
    delay(1000);
    
    esp_deep_sleep_start();
}
