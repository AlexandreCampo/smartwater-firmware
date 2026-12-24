# SmartWater: firmware of a water monitoring buoy

Firmware of the SmartWater buoys, which monitored ponds, streams and canals in Brussels (2021–2023, funded by Innoviris). A buoy sleeps most of the time. At regular intervals it wakes up, reads its probes one after the other, sends the values over LoRaWAN and goes back to sleep. The boards are in [smartwater-hardware](https://github.com/AlexandreCampo/smartwater-hardware).

<p align="center"><img src="docs/img/buoy.jpg" width="400" alt="SmartWater buoy"> &nbsp; <img src="docs/img/network.png" width="360" alt="Buoys, gateways, server and web application"></p>

## What it does

- Measures temperature, pH, dissolved oxygen, conductivity and turbidity, and the battery, temperature and humidity inside the shell. pH, oxygen and conductivity are corrected for the temperature of the water.
- Powers each probe only while it is read, and switches off everything else.
- Packs the eight values into 12 bytes and sends them over LoRaWAN.
- Stays asleep for a day when the battery falls below 3.6 V. A watchdog restarts the buoy if the program hangs.
- Offers a menu over Bluetooth to test every device and to calibrate the probes in the field.

## Build

The firmware was written for the ESP32 with the Arduino environment, in 2023.

1. Install the ESP32 core for Arduino, **version 2**.
2. Install the libraries [arduino-lmic](https://github.com/mcci-catena/arduino-lmic) (choose your region in its configuration), [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus), [Sensirion I2C SHT4x](https://github.com/Sensirion/arduino-i2c-sht4x) and a Base64 library that provides `Base64.h`.
3. Copy `secret.example.h` to `secret.h` and write the keys of your LoRaWAN network in it. This file stays on your computer.
4. Put the files in a folder named `smartWater`, choose the version of your board in `aRobot.h` (`PCB_VERSION`, 45 for the published boards) and the period of the measurements in `smartWater.ino` (`MONITORING_TRANSMIT_DELAY_SECS`, 60 s for tests, 600 s in the field).
5. Compile for the board "ESP32 Dev Module".

## Use

After a reset, the LED strip blinks for ten seconds. Connect to the buoy with a Bluetooth serial terminal and send `menu` during this time, otherwise it joins the network and starts to monitor.

| Command | Effect |
|---|---|
| `menu` | list of the commands |
| `id`, `setid N` | show or set the number of the buoy (1 to 50), which selects its LoRaWAN identifier |
| `atmp`, `aph`, `ado`, `aec` | temperature, pH, dissolved oxygen, conductivity: read and calibrate |
| `t`, `ht`, `bat`, `g` | turbidity, internal humidity and temperature, battery, GPS |
| `scan` | devices found on the I²C bus |
| `start` | start to monitor |

## Data sent

Twelve bytes hold eight values of 12 bits, in pairs. Bytes `b0 b1 b2` give `(b0 << 4) | (b1 & 0x0F)` and `((b1 & 0xF0) << 4) | b2`. A value is multiplied by its maximum and divided by 4095.

| Bytes | First value (maximum) | Second value (maximum) |
|---|---|---|
| 0–2 | turbidity, voltage of the probe (3.33 V) | temperature of the water (40 °C) |
| 3–5 | conductivity (2048 µS/cm) | pH (15) |
| 6–8 | dissolved oxygen (100 mg/L) | battery (8.5 V) |
| 9–11 | temperature inside (80 °C) | humidity inside (100%) |

## Files

| File | Content |
|---|---|
| `smartWater.ino` | states of the program, measurements, encoding |
| `aRobot.*` | the board: pins, power, sleep, Bluetooth, LoRaWAN, LED strip |
| `arTimers.*` | timers that go on during deep sleep |
| `testFunctions.*`, `commands.*` | Bluetooth menu and commands |
| `atlasOem*.*` | drivers of the Atlas Scientific OEM circuits |
| `TCA9534.h`, `TCA9555.h`, `ADS1100.*` | drivers of the GPIO expanders and of the analog converters |

The code is the version of November 2023, for the boards of version 4.5c.

## Article

The buoy, its sensors and its network are described in this article:

> Q. Quevy, M. Lamrini, M. Chkouri, G. Cornetta, A. Touhafi, A. Campo. [Open Sensing System for Long Term, Low Cost Water Quality Monitoring](https://doi.org/10.1109/OJIES.2022.3233919). *IEEE Open Journal of the Industrial Electronics Society* 4, 27–41, 2023.

The firmware published here is a newer version, for the [boards of version 4.5c](https://github.com/AlexandreCampo/smartwater-hardware).

## Credits and license

Alexandre Campo. License: [GNU General Public License, version 3](LICENSE) or later. The drivers of the GPIO expanders build on those of [Rob Tillaart](https://github.com/RobTillaart/TCA9555) and [Hideaki Tai](https://github.com/hideakitai/TCA9534), both under the MIT license. The driver of the ADS1100 comes from ControlEverything.com, and the conversion of dates in `utils.cpp` from [musl](https://musl.libc.org/), under the MIT license.

The two pictures come from the article, under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
