# CyberWatch

A DIY smartwatch project powered by the ESP32-C6, featuring a custom AMOLED interface, Wi-Fi and Bluetooth LE connectivity, and real-time clock synchronization.

> [!NOTE]
> **Project Status:** ✅ Version 1.0 complete. New features may be added in the future.

> [!IMPORTANT]
> CyberWatch is designed to work with **iPhone**. Bluetooth features rely on Apple-specific services
> (Apple Media Service and Apple Notification Center Service), which are not available on Android.

## Preview

|                Clock                |                    Notifications                    |                Music                |
| :---------------------------------: | :-------------------------------------------------: | :---------------------------------: |
| ![Clock](docs/cyberwatch-clock.png) | ![Notifications](docs/cyberwatch-notifications.png) | ![Music](docs/cyberwatch-music.png) |

|                 Settings                  |                Slider                 |                Server                 |
| :---------------------------------------: | :-----------------------------------: | :-----------------------------------: |
| ![Settings](docs/cyberwatch-settings.png) | ![Slider](docs/cyberwatch-slider.png) | ![Server](docs/cyberwatch-server.png) |

## Hardware

This project is being developed for the **Waveshare ESP32-C6-Touch-AMOLED-2.06**.

- **Microcontroller:** ESP32-C6
- **Display:** 2.06-inch AMOLED touchscreen
- **Audio:** ES8311 codec with onboard speaker
- **Development environment:** Arduino IDE
- **Programming language:** C++
- **Companion phone:** iPhone (iOS)

**Official documentation:** [Waveshare ESP32-C6-Touch-AMOLED-2.06](https://docs.waveshare.com/ESP32-C6-Touch-AMOLED-2.06)

## Dependencies

The project uses the following libraries:

| Library          | Version |
| ---------------- | ------- |
| Arduino_DriveBus | 1.0.1   |
| Arduino_GFX      | 1.6.0   |
| NimBLE-Arduino   | 2.6.0   |
| SensorLib        | 0.3.1   |
| XPowersLib       | 0.3.0   |

These versions correspond to the libraries currently used during development.

> [!NOTE]
> Audio playback uses the `ESP_I2S` library, settings are stored with `Preferences`, and the server monitor uses `HTTPClient` and `WiFiClientSecure`. All of them are included with the ESP32 Arduino core.

### Library Installation

Install the required libraries in your Arduino sketchbook's `libraries` directory.

**Default Windows location:**

```text
Documents/
└── Arduino/
    └── libraries/
        ├── Arduino_DriveBus/
        ├── Arduino_GFX/
        ├── NimBLE-Arduino/
        ├── SensorLib/
        └── XPowersLib/
```

> [!IMPORTANT]
> The libraries directory may vary depending on your operating system and Arduino IDE configuration.
>
> You can check your sketchbook location under **File → Preferences → Sketchbook location**. Place the libraries inside its `libraries` subdirectory.

Restart the Arduino IDE after installing the libraries.

For additional installation and hardware configuration instructions, refer to the [official Waveshare documentation](https://docs.waveshare.com/ESP32-C6-Touch-AMOLED-2.06).

### Board Settings

In the Arduino IDE, select the board and set these options under **Tools**:

| Option           | Value                           |
| ---------------- | ------------------------------- |
| Flash Size       | 16MB (128Mb)                    |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |

> [!IMPORTANT]
> The default partition scheme only leaves about 1.25 MB for the program, and CyberWatch does not fit in it
> (you will get a `text section exceeds available space in board` error).
> These options may reset when you reopen the IDE or switch sketches.

> [!WARNING]
> If **Erase All Flash Before Sketch Upload** is enabled, every upload erases the saved settings
> (Bluetooth, volume and brightness) and the iPhone pairing.

## Setup

1. Install the required libraries and configure the ESP32-C6 board in Arduino IDE (see [Board Settings](#board-settings)).
2. Copy `secrets.example.h` to `secrets.h`.
3. Open `secrets.h` and fill in your home Wi-Fi and mobile hotspot credentials.
4. Copy `config.example.h` to `config.h` (required, even if you don't use the server monitor).
5. _(Optional)_ Configure the server monitor in `config.h` (see [Server Monitor](#server-monitor-optional)).
6. Compile and upload the firmware to the ESP32-C6.
7. Pair your iPhone (see [Pairing with iPhone](#pairing-with-iphone)).

> [!WARNING]
> `secrets.h` and `config.h` are ignored by Git and should never be committed to the repository.

> [!TIP]
> The ESP32-C6 only supports 2.4 GHz Wi-Fi. On iPhone, enable **Maximize Compatibility** in **Settings → Personal Hotspot**.

## Pairing with iPhone

CyberWatch advertises the Apple Notifications Center Service (ANCS), so it shows up directly in the iPhone's Bluetooth settings. No extra app is needed.

1. Make sure Bluetooth is **ON** in the watch settings (swipe up from clock page).
2. On the iPhone, open **Settings → Bluetooth** and tap **CYBERWATCH** under **Other Devices**.
3. A 6-digit code appears on the watch. Type it on the iPhone when asked.
4. Once paired, the Bluetooth icon turns green and the watch returns to the clock page.

After the first pairing, the iPhone reconnects automatically whenever it is nearby.

### Pairing again

Both devices store the pairing keys, so to pair again (for example, after switching phones), the pairing must be removed **on both sides**:

1. On the watch: **Settings → ESQUECER IPHONE → ESQUECER**.
2. on the iPhone: **Settings → Bluetooth → ⓘ next to CYBERWATCH → Forget This Device**.

if only one side forgets the pairing, the connection fails with `Failed to encrypt connection` in the Serial Monitor.

## Settings

Swipe up from the clock page to open the settings. Swipe downs to return.

| Option          | Type   | Description                                                                               |
| --------------- | ------ | ----------------------------------------------------------------------------------------- |
| BLUETOOTH       | Toggle | Turns Bluetooth LE on or off                                                              |
| VOLUME          | Slider | Speaker volume (0–100%)                                                                   |
| BRILHO          | Slider | Display brightness (20–100%; the minimum keeps the screen visible)                        |
| ESQUECER IPHONE | Action | Removes the iPhone pairing, after a confirmation screen (only shown when Bluetooth is ON) |

Tapping a slidder option opens apage where the value is adjusted by dragging the knob. Changes are applied immediately.

All settings are saved in flash memory (NVS) and restored when the watch restarts.

## Server Monitor (optional)

An optional second page that checks whether a web server is online. Swipe right from the clock page to open it.

Each time the page is opened, CyberWatch connects to Wi-Fi, sends an HTTPS request to the configured URL and shows the result.
The check runs in the background, so the watch stays responsive (touch, swipes and clock updates) while waiting:

| Status       | LED       | Meaning                                                      |
| ------------ | --------- | ------------------------------------------------------------ |
| `ONLINE`     | 🟢 Green  | The server responded with `200 OK`                           |
| `OFFLINE`    | 🔴 Red    | The server is down (`502`, `503`, `504` or Cloudflare `530`) |
| `UNKNOWN`    | 🟡 Yellow | Unexpected response or no reply from the server              |
| `NO NETWORK` | ⚪ Gray   | CyberWatch could not connect to any Wi-Fi network            |

### Configuration

In `config.h`:

```cpp
#define SERVER_MONITOR_ENABLED true

const char* SERVER_NAME = "MY SERVER";
const char* SERVER_URL  = "https://your-server.com";
```

When disabled (`false`, the default), the page, its navigation arrow and the HTTPS code are removed from the firmware, saving flash memory.

> [!NOTE]
> The request does not verify the server's TLS certificate. This is fine for a simple status check, but don't use it to send sensitive data.

## Display Configuration

The interface is specifically designed for the **Waveshare ESP32-C6-Touch-AMOLED-2.06** display.

UI elements are manually positioned using `setCursor(x, y)` from the Arduino_GFX library.

> [!NOTE]
> The CO5300 display controller ignores drawing operations with odd coordinates or 1-pixel sizes.
> All UI elements use even positions and sizes, and custom helpers (`draw_even_line`, `draw_even_arc`, `fill_even_circle`) draw with 2×2 pixel blocks.

> [!NOTE]
> `displayOff()` puts the CO5300 controller to sleep, and drawing operations sent while it is asleep are ignored.
> When waking the screen, always call `displayOn()` **before** drawing the page.

> [!NOTE]
> The default Arduino_GFX font has no accented characters. Text received from the iPhone
> (track titles and artists) is shown without accents (e.g. "Coração" → "Coracao"),
> unsupported symbols are skipped, and long texts are shortened with "...".

> [!IMPORTANT]
> Cursor coordinates, text sizes, and spacing are tailored to the display's resolution and orientation. Using a different display may require layout adjustments.

## Current Features

- Digital clock interface with large stacked hours and minutes
- Date and weekday display
- Wi-Fi connectivity with automatic fallback to a mobile hotspot
- NTP time synchronization at startup and daily at 4 AM
- Custom AMOLED interface with a persistent header (Bluetooth, Wi-Fi and battery icons)
- Multi-page navigation with swipe gestures and navigation arrows
- Optional server monitor page (ONLINE / OFFLINE / UNKNOWN / NO NETWORK)
- Double-tap to wake the display (always returns to the clock page)
- Automatic screen timeout, reset by any touch or swipe (paused while the pairing code is on screen)
- Battery indicator with charging (green + bolt) and low battery (yellow) states
- Power-up sound and screen wake when the charger is connected
- Light sleep while the screen is off and Bluetooth is turned off in the settings (wakes on touch or every 2 s)
- Wi-Fi icon shown only while connected
- Bluetooth LE connection with iPhone (secure pairing, green icon while connected)
- Shows up in the iPhones's Bluetooth settings for pairing, with the 6-digit pairing code displayed on the watch
- Notifications page (swipe down from the clock page): list of iPhone notifications via Apple Notification Center Service, with pages and read/unread indicators
- Notification bell on the clock page with the number of new notifications
- New notifications wake the screen on the clock page
- Music page (swipe left from the clock page): track title, artist and play/pause, previous and next controls via Apple Media Service (AMS)
- "Nada por aqui" shown when nothing is playing
- Settings page (swipe up from the clock page): Bluetooth toggle, volume and brightness sliders, and forget iPhone, all saved in flash memory

## Development

CyberWatch is developed using the Arduino framework and C++.

The first version is complete: a lightweight, customizable smartwatch interface that shows the time, iPhone notifications and music controls, monitors a web server, and stores its own settings. Future updates may include Android support and new pages.

## Credits

- ES8311 audio codec driver (`es8311.c`, `es8311.h`, `es8311_reg.h`) adapted from the Waveshare ESP32-S3-Touch-AMOLED-2.16 Arduino examples (originally by Espressif), licensed under the [Apache License 2.0](licenses/LICENSE-Apache-2.0.txt).
- Pin definitions (`pin_config.h`) based on the Waveshare ESP32-C6-Touch-AMOLED-2.06 examples.

## License

Copyright © 2026 Giovanna Cardoso Takingami

This project is licensed under the [GNU General Public License v3.0](LICENSE).

For use in closed-source or commercial projects under different terms, please contact me.

Third-party files keep their original licenses (see [Credits](#credits)).
