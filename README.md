# ESP32S3-Offline-Voice-Assistant-ESP-SR
Offline voice recognition on ESP32-S3 using Espressif ESP-SR, WakeNet and MultiNet. Features custom English voice commands, INMP441 I2S microphone input and GPIO control.

# ESP32-S3 Offline Voice Assistant using ESP-SR

An offline voice recognition project based on the **Espressif ESP-SR framework**, featuring WakeNet wake-word detection and MultiNet speech command recognition.

The project uses an ESP32-S3 microcontroller and an INMP441 I2S microphone to recognize voice commands without requiring an internet connection or cloud-based speech recognition services.

## Features

- Offline voice recognition using Espressif ESP-SR.
- Wake-word detection using WakeNet.
- English speech command recognition using MultiNet.
- INMP441 digital I2S microphone support.
- Custom voice command configuration.
- GPIO control through recognized voice commands.
- FreeRTOS-based audio processing and recognition tasks.
- ESP-IDF development environment.

## Hardware Requirements

| Component | Description |
|---|---|
| Microcontroller | ESP32-S3-WROOM-1 N16R8 |
| Flash | 16 MB |
| PSRAM | 8 MB |
| Microphone | INMP441 I2S MEMS microphone |
| Development framework | ESP-IDF 5.5.3 |

## Hardware Connections

### ESP32-S3 to INMP441

| INMP441 Pin | ESP32-S3 GPIO |
|---|---|
| VDD | 3.3V |
| GND | GND |
| SCK / BCLK | GPIO 4 |
| WS / LRCLK | GPIO 5 |
| SD | GPIO 6 |
| L/R | GND |

**Audio configuration:**
- Sample rate: 16 kHz
- Sample format: 16-bit PCM
- Input: Mono
- Microphone interface: I2S

## Software Requirements

- ESP-IDF v5.5.3
- ESP-SR component
- Python environment provided by ESP-IDF
- Visual Studio Code with ESP-IDF extension (optional)

## ESP-SR Architecture

The project uses two main speech recognition engines.

### 1. WakeNet

WakeNet continuously monitors microphone audio for the configured wake word.

Current wake word:

**Hi ESP**

When the wake word is detected, the application switches to command recognition mode.

### 2. MultiNet

MultiNet recognizes predefined English voice commands after wake-word detection.

Current custom command configuration:

| Command ID | Command | Action |
|---|---|---|
| 32 | Light ON | Turn light ON |
| 33 | Light OFF | Turn light OFF |
| 34 | Fan ON | Turn fan ON |
| 35 | Fan OFF | Turn fan OFF |

Multiple phrases can be configured for the same command ID.

The command phrases are configured through the ESP-SR MultiNet configuration and phoneme-generation workflow.

## Recognition Workflow

1. ESP32-S3 initializes the INMP441 microphone.
2. I2S captures audio at 16 kHz.
3. WakeNet continuously monitors incoming audio.
4. The configured wake word, "Hi ESP", is detected.
5. The application activates MultiNet command recognition.
6. MultiNet identifies the spoken command.
7. The application receives the corresponding command ID.
8. After a recognition timeout, the system returns to WakeNet mode.

## Project Structure

```text
ESP32S3-Offline-Voice-Assistant-ESP-SR/
│
├── components/
│   ├── hardware_driver/
│   ├── perf_tester/
│   ├── player/
│   └── sr_ringbuf/
│
├── 04_voice_assistant/
│   ├── main/
│   │   ├── main.c
│   │   ├── audio_input.c
│   │   ├── audio_input.h
│   │   ├── CMakeLists.txt
│   │   └── idf_component.yml
│   │
│   ├── CMakeLists.txt
│   ├── partitions.csv
│   ├── sdkconfig.defaults
│   └── README.md
│
└── README.md
```

*The directory listing is illustrative; adjust it to match the files included in your repository.*

## Building the Project

### 1. Install ESP-IDF

Install ESP-IDF v5.5.3 and configure the ESP32-S3 development environment.

### 2. Clone the repository

```bash
git clone https://github.com/muceetech/ESP32S3-Offline-Voice-Assistant-ESP-SR.git
```

### 3. Enter the project directory

```bash
cd ESP32S3-Offline-Voice-Assistant-ESP-SR/04_voice_assistant
```

### 4. Configure the target

```bash
idf.py set-target esp32s3
```

### 5. Configure the project

```bash
idf.py menuconfig
```

Verify the ESP-SR model configuration, English speech command settings and partition configuration.

### 6. Build

```bash
idf.py build
```

### 7. Flash the firmware

Replace `COM5` with your ESP32-S3 serial port.

```bash
idf.py -p COM5 flash monitor
```

## Model and Partition Configuration

The project uses a dedicated flash partition for ESP-SR speech recognition models.

The model partition must have sufficient capacity for the selected WakeNet, MultiNet and supporting models.

Model binaries are obtained through the ESP-SR component and its model-generation workflow. They are not necessarily included directly in this repository.

Make sure the partition table and ESP-SR model configuration match before flashing.

## Applications

- Offline home automation.
- Voice-controlled robotics.
- Motor and relay control.
- Embedded voice interfaces.
- Internet-independent voice command systems.
- Smart electronic devices.

## Future Development

Planned improvements include:

- ILI9341 TFT display integration.
- Additional voice commands.
- Custom wake-word exploration.
- Arduino peripheral library integration.
- Robot control through voice commands.
- Multi-mode voice assistant.
- Integration with other sensors and embedded devices.

## Technologies Used

- ESP32-S3
- ESP-IDF
- Espressif ESP-SR
- WakeNet
- MultiNet
- FreeRTOS
- I2S
- INMP441 MEMS microphone

## License

Choose and add an appropriate open-source license before redistributing the project. Also check the redistribution terms of Espressif's components and speech models.

## Author

**Mucee Tech**

GitHub: https://github.com/muceetech

---

If you find this project useful, consider starring the repository and sharing your improvements!
