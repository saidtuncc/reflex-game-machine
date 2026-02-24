# ⚡ ESP32 Reflex Game Machine

An embedded reflex game machine powered by **ESP32** — players insert a coin, hit the start button, and try to catch randomly falling rods controlled by 8 servo motors. Built with C++ on the **PlatformIO** framework.

---

## 🎮 How It Works

A coin triggers the machine. After the player presses **Start**, a 5-second countdown begins. Once the countdown ends, 8 rods — arranged in a **semi-circle** above the player — start dropping at **random intervals**. The goal is to catch as many rods as possible before they all fall. After all rods have dropped, the system automatically resets and waits for the next player.

### State Machine

```
  IDLE ──(coin)──▶ COIN_INSERTED ──(button)──▶ COUNTDOWN
                                                   │
                                                   ▼
              RESETTING ◀── GAME_OVER ◀── PLAYING
                  │                        (rods drop randomly)
                  └────────▶ IDLE
```

| State | Description |
|-------|-------------|
| `IDLE` | Waiting for coin — status LED blinks slowly |
| `COIN_INSERTED` | Coin detected — waiting for Start button press |
| `COUNTDOWN` | 5-4-3-2-1 countdown with LED & buzzer feedback |
| `PLAYING` | Rods drop at random intervals (1 – 5 s) |
| `GAME_OVER` | All rods dropped — short pause before reset |
| `RESETTING` | Servos return to hold position sequentially |

---

## 🔌 Circuit & Wiring

### System Overview

```
┌─────────────────────────────────────────────────┐
│                   MACHINE                       │
│                                                 │
│   ┌─────────────┐      ┌──────────────────┐    │
│   │ Coin Sensor │      │   Servo Array    │    │
│   │  (CH-926)   │      │   (8 × SG90)     │    │
│   └──────┬──────┘      └────────┬─────────┘    │
│          │                      │               │
│          │   ┌──────────────┐   │               │
│          └───┤    ESP32     ├───┘               │
│              │   DevKit     │                   │
│          ┌───┤              ├───┐               │
│          │   └──────────────┘   │               │
│          │                      │               │
│   ┌──────┴──────┐      ┌───────┴───────┐       │
│   │Start Button │      │ LED + Buzzer  │       │
│   └─────────────┘      └───────────────┘       │
│                                                 │
└─────────────────────────────────────────────────┘
```

### Pin Mapping

| Component | GPIO | Direction | Notes |
|-----------|------|-----------|-------|
| Servo 1 (Left) | 13 | Output | PWM 50 Hz |
| Servo 2 | 12 | Output | PWM 50 Hz |
| Servo 3 | 14 | Output | PWM 50 Hz |
| Servo 4 | 27 | Output | PWM 50 Hz |
| Servo 5 | 26 | Output | PWM 50 Hz |
| Servo 6 | 25 | Output | PWM 50 Hz |
| Servo 7 | 33 | Output | PWM 50 Hz |
| Servo 8 (Right) | 32 | Output | PWM 50 Hz |
| Coin Sensor (CH-926) | 34 | Input | Interrupt on RISING edge |
| Start Button | 35 | Input | Internal pull-up enabled |
| Status LED | 2 | Output | Built-in blue LED |
| Buzzer | 4 | Output | Optional — audio feedback |

### Power Delivery

| Rail | Spec | Purpose |
|------|------|---------|
| 5 V / 3 A | Switching adapter | Servos + ESP32 |
| GND | Common bus | Shared ground for all components |
| 1000 µF cap | Electrolytic | Servo current-spike protection |

> **Note:** All 8 servos and the ESP32 share a common ground. A bulk decoupling capacitor is strongly recommended to absorb inrush current when multiple servos move simultaneously.

---

## 🏗️ Project Structure

```
reflex-game-machine/
├── include/
│   └── config.h          # Pin definitions & game parameters
├── src/
│   └── main.cpp          # Core firmware — state machine & game logic
├── platformio.ini        # PlatformIO build configuration
└── README.md
```

---

## ⚙️ Configuration

All tunable parameters live in [`include/config.h`](include/config.h):

| Parameter | Default | Description |
|-----------|---------|-------------|
| `SERVO_COUNT` | 8 | Number of servo motors |
| `SERVO_HOLD_ANGLE` | 0° | Rod hold position |
| `SERVO_RELEASE_ANGLE` | 90° | Rod release position |
| `COUNTDOWN_SECONDS` | 5 | Pre-game countdown |
| `MIN_DROP_DELAY_MS` | 1 000 ms | Earliest a rod can drop |
| `MAX_DROP_DELAY_MS` | 5 000 ms | Latest a rod can drop |
| `DEBOUNCE_DELAY_MS` | 50 ms | Button debounce |
| `COIN_DEBOUNCE_MS` | 100 ms | Coin sensor debounce |

---

## 🚀 Build & Flash

### Prerequisites

- [PlatformIO CLI](https://platformio.org/install/cli) or [PlatformIO IDE](https://platformio.org/platformio-ide) (VS Code extension)

### Steps

```bash
# Clone the repository
git clone https://github.com/<your-username>/reflex-game-machine.git
cd reflex-game-machine

# Build
pio run

# Upload to ESP32
pio run -t upload

# Monitor serial output (115200 baud)
pio device monitor
```

---

## 🛠️ Tech Stack

| Layer | Technology |
|-------|-----------|
| MCU | ESP32 DevKit V1 |
| Framework | Arduino (via PlatformIO) |
| Language | C++ |
| Servo Library | [ESP32Servo](https://github.com/madhephaestus/ESP32Servo) v1.1.1 |
| Build System | PlatformIO |

---

## 📝 License

This project is open-source and available under the [MIT License](LICENSE).
