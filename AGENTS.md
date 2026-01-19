# AGENTS.md - Developer Guide for Coding Agents

This document provides guidelines for AI coding agents working on this PlatformIO Arduino project.

## Project Overview

**Platform:** PlatformIO (Arduino Framework)  
**Board:** Arduino Uno (ATmega AVR)  
**Purpose:** MP3 Player with IR remote control and touchscreen display  
**Main Source:** `src/sketch_ir_mp3.ino`

**Key Hardware:**
- Waveshare ILI9486 TFT display (320x480)
- XPT2046 touchscreen controller
- DFRobot DFPlayer Mini (MP3 module)
- iarduino IR receiver (21-key remote)

## Build, Upload & Test Commands

### Build Commands
```bash
# Build the project
pio run

# Build for specific environment
pio run -e uno

# Clean build artifacts
pio clean

# Build with verbose output
pio run -v
```

### Upload Commands
```bash
# Upload to connected board
pio run --target upload

# Upload with specific port
pio run --target upload --upload-port /dev/ttyUSB0

# Monitor serial output after upload
pio run --target upload && pio device monitor
```

### Test Commands
```bash
# Run all tests on Arduino Uno
pio test -e uno

# Run specific test
pio test -e uno -f test_helpers

# Run tests with verbose output
pio test -e uno -v

# Run with specific upload port
pio test -e uno --upload-port /dev/cu.usbmodem2101
```

### Serial Monitor
```bash
# Open serial monitor (115200 baud)
pio device monitor

# Monitor with custom baud rate
pio device monitor -b 115200

# Monitor with filters
pio device monitor --filter send_on_enter
```

### Other Useful Commands
```bash
# List available boards
pio boards atmelavr

# Show project description
pio project metadata

# Update PlatformIO core and libraries
pio upgrade

# Check library dependencies
pio pkg list
```

## Code Style Guidelines

### File Organization
- Main source file: `src/sketch_ir_mp3.ino` (Arduino sketch format, 471 lines)
- Library documentation: `lib/README.md` (external libraries from Arduino IDE)
- Unit tests: `test/test_helpers.cpp` (20 tests)
- All code in single file - no separate headers needed for this project size

### Include Order
1. Standard Arduino/AVR libraries (`SPI.h`, `Wire.h`, `Arduino.h`)
2. Third-party hardware libraries (`Adafruit_GFX.h`, `Waveshare_ILI9486.h`)
3. Application-specific libraries
4. Blank line separator between groups

Example:
```cpp
#include <SPI.h>
#include <Wire.h>
#include <Arduino.h>

#include <Adafruit_GFX.h>
#include <Waveshare_ILI9486.h>
#include <XPT2046_Touchscreen.h>

#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>
#include <iarduino_IR_RX.h>
```

### Naming Conventions
- **Macros/Constants:** `UPPER_SNAKE_CASE` (e.g., `MP3_SS_RX`, `IR_PIN`)
- **Functions:** `camelCase` (e.g., `handleIR`, `drawHeader`, `togglePause`)
- **Variables:** `camelCase` (e.g., `currentTrack`, `volumeLevel`, `lastUiMs`)
- **Global/Static vars:** Prefix with `static` when file-scoped
- **Color constants:** `C_` prefix (e.g., `C_BLACK`, `C_WHITE`, `C_ACCENT`)

### Type Usage
- Use explicit Arduino types: `uint8_t`, `uint16_t`, `uint32_t`, `int16_t`
- Use `bool` for boolean flags (e.g., `paused`, `lastBusyPlaying`)
- Use `unsigned long` sparingly; prefer `uint32_t` for millisecond timestamps
- Cast explicitly when mixing types: `(uint8_t)`, `(int16_t)`

### Function Style
- Use `static` for helper functions not needed outside the file
- Mark `inline` for performance-critical small functions
- Use `void` for functions with no return value
- Keep functions focused on single responsibility

Example:
```cpp
static void setVolume(int v) {
  if (v < 0) v = 0;
  if (v > 30) v = 30;
  volumeLevel = (uint8_t)v;
  mp3.volume(volumeLevel);
}
```

### Comments
- Use `//` for single-line comments
- Section headers with `// =========================`
- Document hardware connections inline with `#define` statements
- Include reference URLs for external documentation (especially hardware specs)
- Avoid obvious comments; focus on "why" not "what"

Example:
```cpp
// =========================
// MP3 Player Configuration
// =========================

// Section 4 bottom: A1 G V 2 A2
#define MP3_SS_RX     A1   // Arduino RX  <- MP3 TX
#define MP3_SS_TX     A2   // Arduino TX  -> MP3 RX
#define MP3_BUSY_PIN  2    // Arduino D2  <- MP3 P (BUSY)
```

### Error Handling
- Check initialization return values (e.g., `mp3.begin()`)
- Display error messages on TFT when critical failures occur
- Use infinite loops `while (true)` for unrecoverable errors
- Add diagnostic output to Serial for debugging

Example:
```cpp
if (!mp3.begin(mp3Serial)) {
  tft.fillScreen(C_BLACK);
  tft.setTextColor(C_RED, C_BLACK);
  tft.print("DFPlayer init FAIL");
  while (true) delay(100);
}
```

### Memory Management
- Minimize dynamic allocation (use static arrays/buffers)
- Be cautious with String objects; prefer `char[]` buffers
- Use `PROGMEM` for large constant data when needed
- Monitor SRAM usage; Arduino Uno has only 2KB

### Formatting
- Indentation: 2 spaces (no tabs)
- Braces: Opening brace on same line (K&R style)
- Line length: Aim for <100 characters; hard limit at 120
- Blank lines: Separate logical sections
- Spacing: Space after keywords (`if`, `for`, `while`), around operators

## Arduino-Specific Guidelines

### Setup and Loop
- `setup()`: Initialize hardware, display splash/errors, set initial state
- `loop()`: Poll inputs, update state, refresh display periodically
- Use `millis()` for non-blocking timing (never use `delay()` in loop unless intentional)

### Pin Configuration
- Always use `pinMode()` in `setup()` for digital pins
- Use `INPUT_PULLUP` for buttons/switches when appropriate
- Document pin assignments clearly with `#define` at top of file

### Serial Communication
- Standard Serial: `115200` baud for debugging
- SoftwareSerial: Hardware-specific (e.g., `9600` for DFPlayer Mini)
- Always call `begin()` in `setup()`

### Peripheral Initialization Order
1. Serial (for early debugging)
2. SPI/I2C buses
3. Display/touchscreen
4. Sensors/modules (IR, MP3, etc.)
5. Start initial operations (play track, etc.)

## Testing Guidelines

### What to Test

**✅ Good candidates for testing:**
- Pure functions without hardware dependencies
- Mathematical calculations (mapping, formatting)
- State machine logic (track navigation)
- Input parsing (IR codes)

**❌ Difficult to test (requires hardware):**
- Display rendering functions
- Hardware I/O (SPI, I2C, GPIO)
- Interrupt handlers
- MP3 player communication

### Writing Tests

- Tests should be in `test/` directory
- Use Unity testing framework (installed automatically)
- Each test file must have `setup()` and `loop()` functions
- Tests run on actual Arduino hardware
- Use `RUN_TEST()` macro in `setup()`
- Use `TEST_ASSERT_*` macros for assertions

### Example Test Structure

```cpp
#include <Arduino.h>
#include <unity.h>

// Function to test
static int add(int a, int b) {
  return a + b;
}

void test_add() {
  TEST_ASSERT_EQUAL(5, add(2, 3));
}

void setup() {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_add);
  UNITY_END();
}

void loop() {}
```

### Current Test Coverage

- `test/test_helpers.cpp` - 20 tests covering:
  - Touchscreen coordinate mapping
  - Time formatting (MM:SS)
  - Track navigation logic
  - IR code parsing

## Common Pitfalls

1. **Forgetting to initialize SPI/Wire** - Call `SPI.begin()` and `Wire.begin()` before peripheral initialization
2. **Integer overflow on `millis()`** - Use subtraction pattern: `(millis() - lastTime) >= interval`
3. **Blocking delays** - Replace `delay()` with millis-based timing
4. **Buffer overruns** - Always use `snprintf()` instead of `sprintf()`
5. **Missing pullups** - Use `INPUT_PULLUP` for floating input pins
6. **Wrong baud rates** - Verify hardware module requirements (DFPlayer uses 9600)

## References

### Development Tools
- [PlatformIO Documentation](https://docs.platformio.org)
- [PlatformIO Unit Testing](https://docs.platformio.org/en/latest/advanced/unit-testing/index.html)
- [Arduino Language Reference](https://www.arduino.cc/reference/en/)

### Hardware Libraries
- [Waveshare ILI9486 Display](https://github.com/waveshare/Waveshare_ILI9486)
- [Waveshare LCD Wiki](https://www.waveshare.com/wiki/3.5inch_RPi_LCD_(A))
- [XPT2046 Touchscreen](https://github.com/waveshare/XPT2046_Touchscreen_Arduino_Library)
- [iarduino MP3 Player Guide](https://wiki.iarduino.ru/page/trema_mp3_player/)
- [iarduino IR RX Documentation](https://iarduino.ru/file/257.html)

## Notes for Agents

- Always build (`pio run`) after making changes to verify compilation
- Test on actual hardware when modifying pin assignments or timing
- Check SRAM/Flash usage with `pio run -v` (look for memory usage report)
- Preserve existing hardware configuration unless explicitly asked to change
- Be cautious with display refresh rates (can cause flicker or slowdowns)
