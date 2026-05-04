# Hardware Reference

## Rev C Hardware Target

This document describes the hardware configuration for the AI Glasses Rev C target as specified in `rev_c_complete_hardware_spec.md`.

## ESP32-S3 Module

**Recommended:** ESP32-S3-MINI-1U-N4R2 (4MB flash, PSRAM)

### Key Features
- Dual-core Xtensa LX7 @ 240MHz
- 512KB SRAM + 8MB PSRAM (OPI)
- Wi-Fi 802.11 b/g/n (2.4 GHz)
- Bluetooth 5 LE (not used in MVP)
- USB OTG support

## Camera Module

**Recommended:** OV2640 or OV5640 with 24-pin DVP interface

### Specifications
- Resolution: Up to 2MP (1600x1200)
- Interface: DVP (Digital Video Port)
- Output: JPEG compressed
- Lens: 120° FOV recommended

### Default Pin Assignment (ESP32-S3)
| Signal | GPIO | Description |
|--------|------|-------------|
| PCLK | 40 | Pixel clock |
| VSYNC | 41 | Vertical sync |
| HREF | 39 | Horizontal reference |
| SIOD/SDA | 18 | I2C data |
| SIOC/SCL | 38 | I2C clock |
| D7 | 48 | Data bit 7 (MSB) |
| D6 | 47 | Data bit 6 |
| D5 | 21 | Data bit 5 |
| D4 | 17 | Data bit 4 |
| D3 | 16 | Data bit 3 |
| D2 | 15 | Data bit 2 |
| D1 | 14 | Data bit 1 |
| D0 | 13 | Data bit 0 (LSB) |
| XCLK | 42 | External clock (20MHz) |
| PWREN | -1 | Power enable (optional) |
| RESET | 43 | Reset pin |

## I2S Microphones

**Recommended:** SPH0645LM4H-B or ICS-43434 (digital MEMS)

### Quantity
- Minimum: 2 microphones (stereo/binaural)
- Recommended: 3 microphones (for beamforming)

### Default Pin Assignment (Primary Mic)
| Signal | GPIO | Description |
|--------|------|-------------|
| SD | 3 | Serial data output |
| WS | 46 | Word select / LRCK |
| SCK | 45 | Serial clock / BCLK |

### Secondary Mic (Optional)
| Signal | GPIO | Description |
|--------|------|-------------|
| SD | 8 | Serial data output |

### Audio Configuration
- Sample Rate: 16kHz (MVP), 48kHz (production)
- Bit Depth: 16-bit
- Format: I2S Philips standard
- Channels: Mono per mic, software mixing

## I2S Audio Output

**Recommended:** MAX98357A (I2S Class D amplifier)

### Default Pin Assignment
| Signal | GPIO | Description |
|--------|------|-------------|
| BCK | 5 | Bit clock |
| WS | 6 | Word select / LRCK |
| DIN | 7 | Serial data input |
| MUTE | -1 | Mute control (optional) |

### Speaker Options
- Bone conduction driver: 4-8Ω, 0.5-1W
- Air conduction speaker: 4-8Ω, 0.5-1W
- Earbud-style: 16-32Ω, 50-100mW

## IMU (Inertial Measurement Unit)

**Recommended:** BMI270 (accelerometer + gyroscope)

### Specifications
- 6-axis: 3-axis accelerometer + 3-axis gyroscope
- Interface: I2C or SPI
- Interrupt: For wake-on-motion

### Default Pin Assignment (I2C)
| Signal | GPIO | Description |
|--------|------|-------------|
| SDA | 1 | I2C data |
| SCL | 2 | I2C clock |
| INT | 44 | Interrupt (optional) |
| VDD | 3.3V | Power |
| GND | GND | Ground |

### Alternative: ICM-42688
- Higher performance option
- Same I2C interface
- Different register map

## Buttons and Controls

### Capture Button
| Signal | GPIO | Description |
|--------|------|-------------|
| BUTTON | 0 | Active-low capture button |

### Configuration
- Internal pullup enabled
- Active-low (pulls to GND when pressed)
- Hardware debouncing recommended (100nF cap)

## Privacy LED

### Pin Assignment
| Signal | GPIO | Description |
|--------|------|-------------|
| LED | 4 | Recording indicator |

### Requirements
- Must be visible when recording
- Hardware-tied preferred (not firmware-only)
- Color: Red recommended for recording

## Battery Monitoring

### ADC Input
| Signal | GPIO | Description |
|--------|------|-------------|
| BAT_ADC | 10 | Battery voltage sense |

### Voltage Divider
- R1 (top): 100kΩ
- R2 (bottom): 100kΩ
- Ratio: 2:1
- Max measurable: ~6.6V (with 3.3V ADC ref)

### LiPo Characteristics
- Full: 4.2V
- Nominal: 3.7V
- Empty: 3.3V

## Power Management

### Recommended PMIC
- Charger: MCP73831 or similar
- Fuel Gauge: MAX17048 (optional)
- Load Switch: TPS229xx series

### Battery Capacity
- Minimum: 250mAh per temple
- Recommended: 400-500mAh total
- Runtime: 2-4 hours (event-based capture)

## Wi-Fi Antenna

### Type
- PCB trace antenna or ceramic chip antenna
- U.FL/IPEX connector for external antenna

### Placement
- Keep away from metal frame
- 5mm keepout zone
- Tune in final enclosure

## Storage (Optional)

### microSD Card
| Signal | GPIO | Description |
|--------|------|-------------|
| CS | 9 | Chip select |
| MOSI | 11 | Master out slave in |
| MISO | 12 | Master in slave out |
| SCK | 13 | SPI clock |

### eMMC (Alternative)
- Faster, more reliable
- Requires different interface
- More expensive

## Debug Headers

### UART Debug
| Signal | Pin | Description |
|--------|-----|-------------|
| TX | Header | USB serial TX |
| RX | Header | USB serial RX |
| GND | Header | Ground |

### SWD/JTAG (Optional)
- For advanced debugging
- Not required for production

## Mechanical Considerations

### PCB Layout
- Two-temple architecture
- No front PCB (bridge-free design)
- Flexible PCB or rigid-flex recommended

### Thermal
- ESP32-S3 can get warm during Wi-Fi transmission
- Provide thermal path to frame
- Avoid direct skin contact with hot components

### Waterproofing
- Conformal coating recommended
- IP54 minimum for outdoor use

## Bill of Materials (Summary)

| Component | Part Number | Qty |
|-----------|-------------|-----|
| MCU Module | ESP32-S3-MINI-1U-N4R2 | 1 |
| Camera | OV2640 24-pin | 1 |
| Microphone | SPH0645LM4H-B | 2-3 |
| Audio Amp | MAX98357A | 1 |
| IMU | BMI270 | 1 |
| Privacy LED | 0603 Red LED | 1 |
| Button | 6x6mm tactile | 1 |
| Battery | LiPo 3.7V 400mAh | 2 |
| Antenna | 2.4GHz chip | 1 |

## Revision History

- Rev A: Initial prototype
- Rev B: Single mic, no IMU
- Rev C: Current target (dual mic, IMU, privacy LED)
