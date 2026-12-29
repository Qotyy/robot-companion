# Robot Companion

[![Build firmware](https://github.com/Qotyy/robot-companion/actions/workflows/build.yml/badge.svg)](https://github.com/Qotyy/robot-companion/actions/workflows/build.yml)

A desktop robot that listens, answers with an LLM and shows emotions. It has two round displays for eyes, a head that turns on a servo, and a 3D-printed body.

<p align="center">
  <img src="docs/robot.jpg" alt="Assembled robot with glowing eyes" width="420">
</p>

**Status: v0.2.** The robot is assembled, and voice, eyes and neck servo work together. The distance sensor is fitted in the body, but the firmware does not use it yet.

## Features

- **Voice conversation:** wake word or button, cloud speech recognition, LLM and speech synthesis through [XiaoZhi](https://github.com/78/xiaozhi-esp32).
- **Animated eyes:** nine expressions, blinking and idle glances, drawn in code on two GC9A01 displays.
- **Moving head:** small gestures while talking. The LLM can also turn the head itself through MCP tools, for example after "turn your head left".
- **Automated builds:** every firmware change is compiled in GitHub Actions and produces one ready-to-flash image.

![Eye expressions](docs/eyes.png)

## How it works

```mermaid
flowchart LR
    Mic[INMP441 microphone] -->|I2S| ESP[ESP32-S3]
    ESP <-->|Wi-Fi| Cloud[XiaoZhi cloud: speech and LLM]
    ESP -->|I2S| Amp[MAX98357A amplifier] --> Speaker
    ESP -->|SPI x2| Eyes[2x GC9A01 displays]
    ESP -->|PWM| Servo[Neck servo]
```

The robot is a separate board inside the XiaoZhi firmware. This repository contains only that board, and CI adds it to a pinned upstream version. Upstream updates therefore cannot break the robot unexpectedly.

| Path | Contents |
|---|---|
| `firmware/board/` | Eyes, neck servo, pin map and board setup (C++) |
| `firmware/register_board.py` | Adds the board to the XiaoZhi build |
| `.github/workflows/` | Firmware build pipeline |
| `hardware/head/` | Head: FreeCAD source, macro and STL files |

## Hardware

ESP32-S3 N16R8, INMP441, MAX98357A with a 40 mm speaker, 2x GC9A01 1.28" displays, 9 g servo, USB power bank. The parts are printed in PLA on a Bambu Lab A1.

<details>
<summary><b>Wiring</b></summary>

| Module | Connections to the ESP32-S3 |
|---|---|
| INMP441 | WS 4, SCK 5, SD 6, L/R to GND, VDD to 3V3 |
| MAX98357A | DIN 7, BCLK 15, LRC 16, VIN and SD to 3V3 |
| Left eye | SCL 12, SDA 11, DC 9, CS 13, RST 10, VCC to 3V3 |
| Right eye | SCL 17, SDA 18, DC 8, CS 14, RST 2, VCC to 3V3 |
| Servo | signal 21, power from 5V |

All grounds are connected together. Left and right are as seen from the front.

</details>

![Head model](docs/head.png)

## Flashing

1. Open the latest successful run in [Actions](https://github.com/Qotyy/robot-companion/actions) and download **robot-firmware**. This needs a GitHub login.
2. Write `merged-binary.bin` to address `0x0` with [esptool-js](https://espressif.github.io/esptool-js/). This erases the saved Wi-Fi settings.
3. Join the `Xiaozhi-XXXX` network and enter your Wi-Fi details.
4. Add the device at [xiaozhi.me](https://xiaozhi.me).

## Roadmap

- [x] Printed body and working voice assistant
- [x] Animated eyes and neck servo
- [x] Assembled head and body
- [ ] Distance and temperature sensors
- [ ] Self-hosted server instead of the cloud service

## Credits

Voice features come from [XiaoZhi ESP32](https://github.com/78/xiaozhi-esp32) (MIT). The code in this repository is also under the [MIT License](LICENSE).
