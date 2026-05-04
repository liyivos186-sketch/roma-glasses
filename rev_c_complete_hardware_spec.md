# Rev C Complete Hardware Spec Target

This is the hardware target needed to support the full `plan.txt` vision as a glasses sensor bridge for an edge/cloud Ambient Cognitive Agent.

The glasses should not run the full AI stack locally. They should capture, buffer, encrypt, and stream reliable context to an edge/cloud system, then play back short responses.

## Required User-Facing Behavior

- No Bluetooth dependency for core operation.
- Preset Wi-Fi credentials stored on-device.
- Button capture: press button, take image, send to API, play returned audio.
- Continuous or event-based audio capture.
- Periodic/low-rate vision capture or low-resolution stream.
- Short spoken responses with low latency.
- Privacy-visible recording state.
- User-controlled pause/silence/save/dismiss controls.

## Minimum Glasses Electronics

| Subsystem | Minimum Rev C target | Why |
| --- | --- | --- |
| Main controller | ESP32-S3 module with PSRAM for MVP, or stronger sensor-bridge processor if continuous capture is required | ESP32 is enough for button/photo and low-rate streaming; continuous capture may need a better camera/audio pipeline, but AI still stays off-device. |
| Camera | 2 MP DVP camera minimum; stronger capture pipeline only if continuous video is required | ESP32 can handle DVP/JPEG-style camera modules; higher-quality continuous video needs a dedicated capture/compression path. |
| Microphones | 2 digital mics minimum, 3 preferred | Conversation assistant needs noise rejection and speaker separation support. |
| Audio output | I2S amp plus speaker or bone-conduction driver | Required for whisper-like AI responses. |
| IMU | 6-axis IMU such as BMI270 / ICM-42688 | Needed for head gestures, activity state, stabilization, and low-power wake events. |
| Storage | microSD or external flash if not using always-connected edge receiver | Needed for rolling buffers when Wi-Fi drops. |
| Power | Charger/power path, protection, fuel gauge, NTC, load switch | Always-on wearables need accurate battery state and safe charging. |
| Wireless | 2.4 GHz Wi-Fi with external antenna | Core no-phone operation depends on stable Wi-Fi. |
| Privacy | Camera/mic LED tied in hardware, not only firmware | User trust and safety. |
| Controls | Capture button plus capacitive/touch or haptic controls | Camera-only gestures are unreliable in poor lighting. |
| Haptics | Optional LRA/coin driver | Silent alerts and confirmation feedback. |

## Recommended Rev C ESP32 Sensor-Bridge Variant

This keeps the design small and close to the current board:

- MCU: `ESP32-S3-MINI-1U-N4R2`.
- Camera: 2 MP OV2640/OV5640 DVP module with verified 24-pin FPC pinout.
- Microphones: two SPH0645/ICS-43434-style I2S microphones, one per temple if possible.
- Audio output: MAX98357A or lower-power speaker/bone-conduction driver.
- IMU: BMI270 or ICM-42688 on I2C/SPI.
- Storage: optional microSD if mechanical fit allows; otherwise edge receiver must provide rolling buffer.
- Battery: 250-500 mAh total practical target, split across temples or external neckband for longer runtime.
- Antenna: U.FL/IPEX flex antenna tuned in final frame.

Expected capability:

- Button image capture: yes.
- Short audio clips: yes.
- Low-rate audio streaming: possible but battery-sensitive.
- Low-res frame upload: yes.
- True continuous video: limited and battery-sensitive.
- AI reasoning, memory, diarization, face/person recognition, and planning: edge/cloud only.

## Recommended Rev C Continuous-Streaming Sensor-Bridge Variant

Use this only if the project truly needs more reliable continuous multi-modal capture from the glasses:

- Processor: stronger sensor-bridge processor with hardware camera/audio capture, compression support, and enough RAM for buffering.
- Camera: camera interface matched to that processor, likely not ESP32 DVP if video quality/latency matters.
- Audio: codec/DSP or multi-mic PDM/I2S front end for cleaner capture before edge/cloud processing.
- Storage: eMMC, microSD, or external flash for rolling buffers when Wi-Fi drops.
- Wireless: Wi-Fi with tested antenna layout.
- PMIC: proper fuel gauge, charger, buck/boost rails, thermal monitoring.
- Mechanical: thicker temples, rigid-flex, thermal spreader.

Expected capability:

- Continuous audio/video streaming: realistic.
- Local capture preprocessing/compression: realistic.
- Device wake/event filtering: realistic.
- AI reasoning and memory: still edge/cloud by design.
- Ray-Ban-thin first prototype: unlikely.

## Battery Reality

Always-on operation is the hardest physical constraint.

Rough expectations:

- ESP32 still-image/event mode: feasible with small glasses battery.
- ESP32 continuous Wi-Fi audio/video: short runtime, likely under an hour depending on duty cycle.
- Continuous streaming processor path: needs larger battery, aggressive sleep, or off-frame battery.
- Practical product path: event-based capture plus edge/cloud, not full-rate constant streaming.

## Required Edge/Cloud Interfaces

The glasses firmware should expose:

- TLS-secured device identity.
- Wi-Fi provisioning and stored network profiles.
- `/capture/image` or button-triggered upload.
- Audio chunk upload stream.
- Optional frame upload stream.
- Audio playback stream from server to device.
- Device state telemetry: battery, RSSI, temperature, storage, privacy state.
- OTA update path.

## Privacy/Safety Hardware Requirements

For the full plan, add these before serious field use:

- Physical camera/mic indicator LED.
- Physical privacy/pause input.
- Server-side retention controls.
- Local encrypted device identity.
- User dashboard for deleting/correcting memories.
- Known-person recognition only with explicit user approval.

## Rev B To Rev C Delta

Current Rev B already has:

- ESP32-S3 module footprint.
- Camera FPC.
- One I2S mic.
- I2S audio amp and speaker pads.
- Capture button.
- U.FL antenna.
- Two-temple architecture with no front PCB.

Rev C should add:

- PSRAM module locked in BOM and board value.
- Second/third microphone.
- IMU.
- Privacy LED.
- Battery fuel gauge/NTC/protection details.
- Optional storage.
- More formal schematic/ERC flow.
- Frame-driven antenna and battery layout.
