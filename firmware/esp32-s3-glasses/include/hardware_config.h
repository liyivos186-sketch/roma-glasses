/**
 * Hardware Configuration for AI Glasses Rev C
 * 
 * All pin assignments and hardware settings are configurable here.
 * Adjust these values to match your specific PCB design.
 */

#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H

// ============================================================================
// CAMERA CONFIGURATION (OV2640/OV5640 DVP)
// ============================================================================
#define CAMERA_PIN_PCLK     40   // Pixel clock
#define CAMERA_PIN_VSYNC    41   // Vertical sync
#define CAMERA_PIN_HREF     39   // Horizontal reference
#define CAMERA_PIN_SIOD     18   // I2C data (SDA)
#define CAMERA_PIN_SIOC     38   // I2C clock (SCL)
#define CAMERA_PIN_D7       48   // Data bit 7
#define CAMERA_PIN_D6       47   // Data bit 6
#define CAMERA_PIN_D5       21   // Data bit 5
#define CAMERA_PIN_D4       17   // Data bit 4
#define CAMERA_PIN_D3       16   // Data bit 3
#define CAMERA_PIN_D2       15   // Data bit 2
#define CAMERA_PIN_D1       14   // Data bit 1
#define CAMERA_PIN_D0       13   // Data bit 0
#define CAMERA_PIN_XCLK     42   // External clock
#define CAMERA_PIN_PWREN    -1   // Power enable (-1 if not used)
#define CAMERA_PIN_RESET    43   // Reset pin

#define CAMERA_XCLK_FREQ    20000000  // 20MHz XCLK
#define CAMERA_PIXEL_FORMAT PIXFORMAT_JPEG
#define CAMERA_FRAME_SIZE   FRAMESIZE_VGA  // 640x480, use FRAMESIZE_SVGA for 800x600

// ============================================================================
// I2S MICROPHONE CONFIGURATION (SPH0645/ICS-43434)
// ============================================================================
// Primary microphone (left temple)
#define I2S_MIC_SD          3     // Serial data out
#define I2S_MIC_WS          46    // Word select / LRCK
#define I2S_MIC_SCK         45    // Serial clock / BCLK

// Secondary microphone (right temple) - optional
#define I2S_MIC_SD_2        8     // Serial data out (mic 2)
#define I2S_MIC_USE_SECONDARY 0   // Set to 1 if using second mic

// I2S configuration
#define I2S_PORT            I2S_NUM_0
#define I2S_SAMPLE_RATE     16000  // 16kHz sample rate
#define I2S_BITS_PER_SAMPLE I2S_BITS_PER_SAMPLE_16BIT
#define I2S_CHANNEL_FMT     I2S_CHANNEL_FMT_ONLY_LEFT  // Mono capture
#define I2S_AUDIO_BUF_LEN   256    // Samples per buffer

// ============================================================================
// I2S AUDIO OUTPUT CONFIGURATION (MAX98357A)
// ============================================================================
#define I2S_OUT_BCK         5     // Bit clock
#define I2S_OUT_WS          6     // Word select / LRCK
#define I2S_OUT_DATA        7     // Serial data in
#define I2S_OUT_MUTE        -1    // Mute pin (-1 if not used)
#define I2S_OUT_PORT        I2S_NUM_1

// ============================================================================
// IMU CONFIGURATION (BMI270 / ICM-42688)
// ============================================================================
#define IMU_TYPE_BMI270     1     // Set to 1 for BMI270, 0 for ICM-42688
#define IMU_I2C_SDA         1     // I2C data
#define IMU_I2C_SCL         2     // I2C clock
#define IMU_I2C_FREQ        400000 // 400kHz I2C
#define IMU_INT_PIN         44    // Interrupt pin (-1 if not used)

// ============================================================================
// BUTTON CONFIGURATION
// ============================================================================
#define CAPTURE_BUTTON_PIN  0     // Capture button GPIO
#define PAUSE_BUTTON_PIN    -1    // Pause button (-1 if not used)
#define BUTTON_PULLUP       true  // Use internal pullup
#define BUTTON_ACTIVE_LOW   true  // Button pulls low when pressed

// ============================================================================
// PRIVACY LED CONFIGURATION
// ============================================================================
#define PRIVACY_LED_PIN     4     // Privacy indicator LED
#define PRIVACY_LED_ON      HIGH  // LED state when recording
#define PRIVACY_LED_OFF     LOW   // LED state when idle

// ============================================================================
// BATTERY MONITORING CONFIGURATION
// ============================================================================
#define BATTERY_ADC_PIN     10    // ADC pin for battery voltage
#define BATTERY_ADC_UNIT    ADC_UNIT_1
#define BATTERY_ADC_CHANNEL ADC1_CHANNEL_0
#define BATTERY_ADC_ATTEN   ADC_ATTEN_DB_11  // 0-3.3V range
#define BATTERY_VOLTAGE_REF 3.3f   // Reference voltage
#define BATTERY_MAX_VOLTAGE 4.2f   // Fully charged LiPo
#define BATTERY_MIN_VOLTAGE 3.3f   // Empty LiPo
#define BATTERY_DIVIDER_RATIO 2.0f // Voltage divider ratio (R1+R2)/R2

// ============================================================================
// WI-FI CONFIGURATION
// ============================================================================
#define WIFI_SSID           "YourNetworkSSID"     // Preset Wi-Fi SSID
#define WIFI_PASSWORD       "YourNetworkPassword" // Preset Wi-Fi password
#define WIFI_RECONNECT_DELAY 5000  // ms between reconnect attempts
#define WIFI_MAX_RETRIES    10     // Max retries before deep sleep

// ============================================================================
// BACKEND SERVER CONFIGURATION
// ============================================================================
#define BACKEND_HOST        "192.168.1.100"  // Backend server IP/hostname
#define BACKEND_PORT        8080            // Backend server port
#define BACKEND_USE_HTTPS   false           // Set true for production
#define BACKEND_DEVICE_ID   "glasses-001"   // Unique device identifier
#define BACKEND_API_KEY     "your-api-key"  // Device authentication key

// Upload endpoints
#define ENDPOINT_IMAGE_UPLOAD   "/api/v1/devices/upload/image"
#define ENDPOINT_AUDIO_UPLOAD   "/api/v1/devices/upload/audio"
#define ENDPOINT_TELEMETRY      "/api/v1/devices/telemetry"
#define ENDPOINT_RESPONSE_POLL  "/api/v1/devices/response"

// ============================================================================
// OTA UPDATE CONFIGURATION
// ============================================================================
#define OTA_ENABLED           true
#define OTA_ENDPOINT          "/api/v1/devices/ota"
#define OTA_CHECK_INTERVAL_MS 3600000  // Check every hour

// ============================================================================
// TELEMETRY CONFIGURATION
// ============================================================================
#define TELEMETRY_INTERVAL_MS 30000  // Send telemetry every 30 seconds
#define TEMPERATURE_SENSOR    INTERNAL  // Use internal temperature sensor

// ============================================================================
// AUDIO CAPTURE CONFIGURATION
// ============================================================================
#define AUDIO_CAPTURE_DURATION_MS 2000  // Capture 2 seconds of audio
#define AUDIO_TRIGGER_THRESHOLD   500   // VAD threshold (adjust as needed)
#define AUDIO_BUFFER_SIZE         4096  // Ring buffer size in samples

// ============================================================================
// POWER MANAGEMENT CONFIGURATION
// ============================================================================
#define DEEP_SLEEP_TIMEOUT_MS   300000  // Deep sleep after 5 minutes idle
#define LIGHT_SLEEP_TIMEOUT_MS  60000   // Light sleep after 1 minute idle
#define WAKE_ON_BUTTON          true    // Wake on button press
#define WAKE_ON_IMU             false   // Wake on motion (requires interrupt)

#endif // HARDWARE_CONFIG_H
