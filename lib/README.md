# Libraries Directory

This directory is for project-specific (private) libraries. However, this project uses external libraries from Arduino IDE.

## Required Libraries

This project requires the following libraries. They are automatically loaded from `~/Documents/Arduino/libraries` via `lib_extra_dirs` in `platformio.ini`.

### 1. Adafruit GFX Library
**Purpose:** Base graphics library for displays  
**Version:** 1.12.4+  
**PlatformIO ID:** `adafruit/Adafruit GFX Library`  
**Links:**
- [GitHub](https://github.com/adafruit/Adafruit-GFX-Library)
- [Documentation](https://learn.adafruit.com/adafruit-gfx-graphics-library)

### 2. Waveshare ILI9486
**Purpose:** Driver for Waveshare 3.5"/4" TFT display  
**Version:** 2.0.0+  
**Arduino Library Name:** `Waveshare_ILI9486-2.0.0`  
**Links:**
- [Waveshare Official GitHub](https://github.com/waveshare/Waveshare_ILI9486)
- [Waveshare Wiki - 3.5" LCD](https://www.waveshare.com/wiki/3.5inch_RPi_LCD_(A))
- [Waveshare Wiki - 4" LCD](https://www.waveshare.com/wiki/4inch_RPi_LCD_(A))
- [Alternative (ImpulseAdventure)](https://github.com/ImpulseAdventure/Waveshare_ILI9486)

### 3. XPT2046 Touchscreen
**Purpose:** Touchscreen controller driver  
**Version:** 1.4.0+  
**Arduino Library Name:** `XPT2046_Touchscreen-1.4.0`  
**Links:**
- [Waveshare Official GitHub](https://github.com/waveshare/XPT2046_Touchscreen_Arduino_Library)
- [Paul Stoffregen GitHub](https://github.com/PaulStoffregen/XPT2046_Touchscreen)
- [XPT2046 Datasheet](https://www.waveshare.com/w/upload/a/ae/XPT2046-CN.pdf)

### 4. DFRobotDFPlayerMini
**Purpose:** MP3 player module control library  
**Version:** 1.0.5+  
**Arduino Library Name:** `DFRobotDFPlayerMini`  
**Links:**
- [GitHub](https://github.com/DFRobot/DFRobotDFPlayerMini)
- [DFPlayer Wiki](https://wiki.dfrobot.com/DFPlayer_Mini_SKU_DFR0299)
- [Russian Guide](https://wiki.iarduino.ru/page/trema_mp3_player/)

### 5. iarduino IR RX
**Purpose:** Infrared receiver library (21-key remote)  
**Version:** 1.0.3+  
**Arduino Library Name:** `iarduino_IR-1.0.3`  
**Links:**
- [iarduino.ru](https://iarduino.ru/shop/Sensory-Datchiky/infrakrasnyy-priemnik-trema-modul.html)
- [Documentation (PDF)](https://iarduino.ru/file/257.html)
- [Examples](https://wiki.iarduino.ru/page/infrakrasnyy-priemnik/)

### 6. Unity (Testing Framework)
**Purpose:** Unit testing framework  
**Version:** 2.6.0+  
**PlatformIO ID:** `throwtheswitch/Unity`  
**Links:**
- [GitHub](https://github.com/ThrowTheSwitch/Unity)
- [Documentation](http://www.throwtheswitch.org/unity)

## Installation

### Using PlatformIO (Recommended)

Most libraries are installed automatically via `lib_deps` in `platformio.ini`:

```ini
lib_deps = 
    adafruit/Adafruit GFX Library
```

### Using Arduino IDE

Install the following libraries via Arduino Library Manager:

1. Open Arduino IDE
2. Go to **Sketch → Include Library → Manage Libraries**
3. Search and install each library:
   - `Adafruit GFX Library`
   - `Waveshare ILI9486`
   - `XPT2046_Touchscreen`
   - `DFRobotDFPlayerMini`
   - `iarduino IR`

Libraries will be installed to `~/Documents/Arduino/libraries/`

## Library Configuration

The project is configured to use external Arduino libraries:

**platformio.ini:**
```ini
lib_extra_dirs = ~/Documents/Arduino/libraries
```

This allows PlatformIO to use libraries installed via Arduino IDE without duplicating them in the project.

## More Information

- [PlatformIO Library Management](https://docs.platformio.org/page/librarymanager/index.html)
- [PlatformIO Library Dependency Finder](https://docs.platformio.org/page/librarymanager/ldf.html)
