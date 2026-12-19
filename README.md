# ESP32-C3 Retro Gaming Console

A handheld retro gaming console developed using the ESP32-C3 Super Mini microcontroller. It features a TFT display, six-button controls and four classic games with an interactive gaming interface.

## Features

- Four playable games:
  - Snake
  - Flappy Bird
  - Space Shooter
  - Breakout
- 1.69-inch ST7789 TFT colour display (240 × 280 resolution).
- Six physical buttons for game controls and navigation.
- Interactive menus and game selection.
- High-score tracking.
- Custom retro gaming splash screen and interface.
- Compact handheld hardware design.
  
## Hardware Components

- ESP32-C3 Super Mini microcontroller
- 1.69-inch ST7789 TFT colour display (240 × 280)
- Six push buttons for game controls
- 1000 mAh rechargeable Li-ion battery
- TP4056 Type-C battery charging module
- Perfboard and connecting wires
- Power ON/OFF switch

## Pin Connections

### TFT Display (ST7789)

| Display Pin | ESP32-C3 GPIO |
|---|---|
| SCK | GPIO 4 |
| SDA | GPIO 6 |
| DC | GPIO 7 |
| CS | GPIO 5 |
| RST | GPIO 10 |
| VCC | 3.3V |
| GND | GND |
| BLK | 3.3V |

### Push Buttons

All buttons are connected between the GPIO pin and GND. Internal pull-up resistors are enabled in the firmware.

| Button | ESP32-C3 GPIO |
|---|---|
| UP | GPIO 0 |
| DOWN | GPIO 1 |
| LEFT | GPIO 3 |
| RIGHT | GPIO 2 |
| SELECT | GPIO 20 |
| BACK | GPIO 21 |

### Power Supply Connections

| Component / Pin | Connection |
|---|---|
| Battery Positive (+) | TP4056 B+ |
| Battery Negative (−) | TP4056 B− |
| TP4056 OUT+ | ON/OFF switch terminal 1 |
| ON/OFF switch terminal 2 | ESP32-C3 5V |
| TP4056 OUT− | ESP32-C3 GND |

**Battery:** 1000 mAh rechargeable Li-ion battery  
**Charging Module:** TP4056 Type-C

## Software Requirements

- Arduino IDE
- ESP32 Board Package
- Adafruit GFX Library
- Adafruit ST7789 Library
- SPI Library
- Preferences Library (ESP32)

## How to Upload the Firmware

1. Install and open Arduino IDE.
2. Install the ESP32 board package.
3. Install the required Adafruit libraries.
4. Open `Complete_Code_ESP32_C3.ino`.
5. Make sure `splash.h` is available in the same sketch folder.
6. Connect the ESP32-C3 Super Mini to your computer using a USB cable.
7. Select the ESP32-C3 board and the correct COM port.
8. Click **Upload**.
9. Once uploading is complete, reset the board and enjoy the games!

## Project Structure

```text
ESP32-C3-Retro-Gaming-Console/
│
├── Complete_Code_ESP32_C3.ino
│   └── Main firmware containing all four games,
│       menus, controls and high-score management.
│
├── splash.h
│   └── Custom retro gaming splash screen graphics.
│
├── Gaming Console Front.jpeg
│   └── Front view of the completed console.
│
├── Gaming Console Back.jpeg
│   └── Back view showing the hardware assembly.
│
└── README.md
    └── Project documentation.
```
  
## Games Included

### 1. Snake
Control the snake, collect food and avoid collisions.

### 2. Flappy Bird
Navigate the bird through obstacles without crashing.

### 3. Space Shooter
Control a spaceship and shoot incoming enemies.

### 4. Breakout
Break the bricks using a moving paddle and bouncing ball.

## Technical Highlights

- Embedded C++ firmware development.
- GPIO-based button input handling.
- SPI communication with ST7789 TFT display.
- Custom graphics and game animations using Adafruit GFX.
- Game-state management and menu navigation.
- Persistent high-score storage using ESP32 Preferences (NVS).
- Rechargeable battery-powered hardware design.

## Future Improvements

- Custom-designed PCB for a compact hardware layout.
- Improved enclosure for a polished handheld design.
- Battery-level monitoring.
- Additional retro games.
- Improved power management and battery efficiency.



## Project Photos

### Front View
![Gaming Console Front](Gaming%20Console%20Front.jpeg)

### Back View
![Gaming Console Back](Gaming%20Console%20Back.jpeg)
