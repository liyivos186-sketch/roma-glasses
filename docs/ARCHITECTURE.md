# AI Glasses System Architecture

## Overview

This document describes the architecture for the AI Glasses MVP based on the product vision in `plan.txt` and hardware target in `rev_c_complete_hardware_spec.md`.

## Core Concept

The glasses function as a **Wi-Fi sensor bridge** that captures multimodal data (camera, audio, IMU) and streams it to an edge/cloud AI system. The heavy processing (speech-to-text, vision analysis, memory, reasoning) happens off-device. The glasses receive short audio responses for playback.

## Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────────────┐
│                         GLASSES (ESP32-S3)                              │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐               │
│  │ Camera   │  │ I2S Mics │  │ IMU      │  │ Button   │               │
│  │ OV2640   │  │ 2-3 mics │  │ BMI270   │  │ Capture  │               │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬─────┘               │
│       │             │             │             │                       │
│       └─────────────┴─────────────┴─────────────┘                       │
│                           │                                             │
│                    ┌──────▼──────┐                                      │
│                    │ ESP32-S3    │                                      │
│                    │ - Wi-Fi     │                                      │
│                    │ - PSRAM     │                                      │
│                    │ - JPEG enc  │                                      │
│                    └──────┬──────┘                                      │
│                           │                                             │
│  ┌──────────┐  ┌──────────▼──────┐  ┌──────────┐                       │
│  │ Privacy  │  │ I2S Audio Amp   │  │ Battery  │                       │
│  │ LED      │  │ MAX98357A       │  │ Monitor  │                       │
│  └──────────┘  └────────┬────────┘  └──────────┘                       │
│                         │                                               │
│                    Speaker/Bone                                         │
│                    Conduction                                           │
└─────────────────────────────────────────────────────────────────────────┘
         │
         │ HTTPS/WSS (TLS)
         │ - Image upload
         │ - Audio chunks
         │ - Telemetry
         │ - Download audio response
         ▼
┌─────────────────────────────────────────────────────────────────────────┐
│                      EDGE/CLOUD BACKEND                                 │
│                                                                         │
│  ┌──────────────────────────────────────────────────────────────┐      │
│  │ API Gateway (FastAPI)                                        │      │
│  │ - /api/v1/devices/{id}/upload/image                          │      │
│  │ - /api/v1/devices/{id}/upload/audio                          │      │
│  │ - /api/v1/devices/{id}/telemetry                             │      │
│  │ - /api/v1/devices/{id}/response                              │      │
│  └──────────────────────────────────────────────────────────────┘      │
│                           │                                             │
│         ┌─────────────────┼─────────────────┐                          │
│         ▼                 ▼                 ▼                          │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐                     │
│  │ Speech-to-  │  │ Vision      │  │ Memory &    │                     │
│  │ Text        │  │ Analysis    │  │ Context     │                     │
│  │ (Whisper)   │  │ (CLIP/YOLO) │  │ (Vector DB) │                     │
│  └──────┬──────┘  └──────┬──────┘  └──────┬──────┘                     │
│         │                │                │                             │
│         └────────────────┼────────────────┘                             │
│                          ▼                                              │
│                  ┌───────────────┐                                      │
│                  │ LLM Orchestr. │                                      │
│                  │ - Context     │                                      │
│                  │ - Reasoning   │                                      │
│                  │ - Response    │                                      │
│                  └───────┬───────┘                                      │
│                          │                                              │
│                  ┌───────▼───────┐                                      │
│                  │ TTS Engine    │                                      │
│                  │ (Audio out)   │                                      │
│                  └───────────────┘                                      │
│                                                                         │
│  ┌──────────────────────────────────────────────────────────────┐      │
│  │ Data Layer                                                   │      │
│  │ - PostgreSQL (events, devices, users)                        │      │
│  │ - Vector DB (memories, faces, embeddings)                    │      │
│  │ - Object Storage (images, audio, video)                      │      │
│  │ - Redis (real-time pub/sub, caching)                         │      │
│  └──────────────────────────────────────────────────────────────┘      │
└─────────────────────────────────────────────────────────────────────────┘
         │
         │ REST/WebSocket
         ▼
┌─────────────────────────────────────────────────────────────────────────┐
│                         DASHBOARD                                       │
│ - Recent events                                                         │
│ - Device state                                                          │
│ - Memory management                                                     │
│ - Retention settings                                                    │
│ - Recognition records                                                   │
└─────────────────────────────────────────────────────────────────────────┘
```

## Data Flow

### 1. Capture Flow (Button Press)

1. User presses capture button on glasses
2. ESP32-S3:
   - Captures single image from camera (JPEG)
   - Captures 2-second audio clip from I2S mics
   - Reads current IMU data (orientation, motion)
   - Reads battery level, RSSI, temperature
   - Turns on privacy LED
3. ESP32-S3 creates multipart upload:
   - Image (JPEG, ~50-200KB)
   - Audio (WAV/PCM, ~32KB at 16kHz/16-bit mono)
   - Telemetry JSON
4. Uploads via HTTPS POST to backend
5. Backend:
   - Stores raw assets in object storage
   - Creates event record in PostgreSQL
   - Queues for async processing
6. Async workers:
   - Run speech-to-text on audio
   - Run vision analysis on image
   - Extract entities, faces, objects
   - Query memory/context
   - Generate short response via LLM
   - Convert response to audio via TTS
7. Backend pushes audio response to glasses (or glasses polls)
8. Glasses play audio through I2S amp/speaker
9. Privacy LED turns off

### 2. Continuous Audio Flow (Optional)

1. Glasses buffer audio in 1-second chunks
2. When voice activity detected or on schedule, upload chunk
3. Backend accumulates chunks, runs continuous STT
4. On conversation boundary, trigger full analysis

### 3. Telemetry Flow

1. Glasses send heartbeat every 30 seconds:
   - Battery percentage
   - Wi-Fi RSSI
   - Internal temperature
   - Storage free space
   - Privacy state (recording/paused)
2. Backend updates device status in database
3. Dashboard shows real-time device state

## Components

### Firmware (`/firmware`)

- PlatformIO project for ESP32-S3
- Wi-Fi connection manager with preset credentials
- Camera driver (OV2640/OV5640)
- I2S microphone driver (SPH0645/ICS-43434)
- I2S audio output (MAX98357A)
- IMU driver (BMI270/ICM-42688)
- HTTPS client for secure uploads
- Audio player for response playback
- OTA update support
- Power management

### Backend (`/backend`)

- FastAPI application
- REST API for device communication
- WebSocket for real-time responses
- Async task queue (Celery/RQ)
- AI service integrations:
  - Speech-to-text (Whisper)
  - Vision (CLIP, YOLO, face recognition)
  - LLM (OpenAI-compatible)
  - TTS (Piper, ElevenLabs, or similar)
- Database models and migrations
- Authentication and device identity

### Dashboard (`/dashboard`)

- React/Next.js or simple HTML/JS
- Event timeline
- Device status
- Memory browser
- Settings management
- Delete/correct memories

### Documentation (`/docs`)

- API documentation
- Hardware pinout reference
- Build and flash instructions
- Deployment guide

## Security Considerations

1. **Device Identity**: Each glasses unit has a unique device ID and TLS certificate
2. **Encrypted Transport**: All communication over HTTPS/WSS
3. **Privacy LED**: Hardware-tied indicator when camera/mic active
4. **Data Retention**: Configurable retention policies
5. **User Control**: Dashboard for deleting/correcting memories
6. **Known Persons**: Only with explicit user approval

## Limitations (MVP)

1. No continuous video streaming (battery constraint)
2. No on-device AI inference
3. Single-person conversations work best
4. Face recognition requires pre-registered faces
5. Latency depends on network quality (target: <3s response)
6. Battery life: ~2-4 hours with periodic capture

## Future Upgrades

1. Stronger processor for continuous low-rate video
2. On-device wake word detection
3. Edge compute box for lower latency
4. Multi-mic beamforming
5. LTE/5G connectivity
6. AR display overlay
7. Advanced gesture recognition
