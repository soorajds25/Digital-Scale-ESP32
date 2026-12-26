# ESP32 Digital Weighing Scale

<img width="3072" height="4096" alt="image" src="https://github.com/user-attachments/assets/e06e687d-8703-4f20-99b7-448719baa1ec" />

## Components

* ESP32 DevKit V1 (30-pin)
* HX711 Load Cell Amplifier
* Load Cell (4-wire)
* 1.8" TFT Display
* MH-Mini-360 Buck Converter
* 2-pin JST Power Connector & Switch
* 4-Button Array (optional, JST XH2.54 6-pin)

## Schematic & Wiring
### TFT Display
| Display | ESP32 |
| --- | --- |
| VCC / LED | 3V3 |
| GND | GND |
| RESET | GPIO 15 |
| D/C (A0) | GPIO 19 |
| MOSI | GPIO 23 |
| SCK | GPIO 18 |
| CS | GPIO 5 |

### HX711
| HX711 | Connection |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| DAT | GPIO 27 |
| CLK | GPIO 14 |
| E+ | Red |
| E- | Black |
| A- | White |
| A+ | Green |

### Button Array (Optional)
| Pin | ESP32 |
| --- | --- |
| BUT1 | GPIO 26 |
| BUT2 | GPIO 25 |
| BUT3 | GPIO 33 |
| BUT4 | GPIO 32 |
| GND | GND |
| 3V3 | *Not connected on PCB* |

> **Note:** The `3V3` pin on the button array header isn't connected on the PCB. Bridge it manually if your button module needs power.

## Libraries Required

Install these in the Arduino IDE Library Manager:
* **Adafruit GFX Library**
* **Adafruit ST7735 and ST7789 Library**
* **HX711** (by Bogdan Necula)

## Calibration

1. Upload the calibration sketch to the ESP32.
2. Open the Serial Monitor at **115200** baud.
3. Keep the scale empty when prompted (`Tare... remove any weights from the scale.`).
4. When prompted (`Place a known weight on the scale...`), put a known weight on the load cell (for example, 100g or 500g).
5. Note the `Result:` reading printed in the Serial Monitor.
6. Calculate your calibration factor:
7. CALIBRATION_FACTOR = reading / known_weight
