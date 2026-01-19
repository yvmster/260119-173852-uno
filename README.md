# Arduino MP3 Player

[![PlatformIO](https://img.shields.io/badge/PlatformIO-Arduino-orange)](https://platformio.org/)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Arduino](https://img.shields.io/badge/Arduino-Uno-00979D?logo=arduino)](https://www.arduino.cc/)

MP3-плеер на базе Arduino Uno с ИК-пультом и сенсорным экраном.

**GitHub:** [yvmster/arduino_mp3_player](https://github.com/yvmster/arduino_mp3_player)

## Описание

Полнофункциональный MP3-плеер с визуальным интерфейсом на TFT-дисплее, управляемый через инфракрасный пульт и сенсорный экран.

## Возможности

- ▶️ **Воспроизведение MP3** - DFPlayer Mini модуль с SD-картой
- 🎮 **ИК-пульт** - полное управление (play/pause, next/prev, громкость, прямой выбор трека)
- 📱 **Сенсорный экран** - TFT дисплей 320x480 с тачскрином
- ⏱️ **Таймер** - отображение времени воспроизведения
- 📊 **Прогресс-бар** - визуальная индикация прогресса трека
- 🔢 **Прямой ввод** - набор номера трека цифрами на пульте

## Железо

### Основные компоненты

- **Микроконтроллер:** Arduino Uno (ATmega328P)
- **Дисплей:** Waveshare ILI9486 TFT 320x480 (3.5" или 4")
- **Тачскрин:** XPT2046
- **MP3-модуль:** DFRobot DFPlayer Mini
- **ИК-приёмник:** iarduino IR RX (21-key remote)

### Пины подключения

#### MP3 модуль (DFPlayer Mini)
- **RX (Arduino A1)** ← TX (DFPlayer)
- **TX (Arduino A2)** → RX (DFPlayer)
- **D2** ← BUSY (DFPlayer)

#### ИК-приёмник
- **A3** ← OUT (IR receiver)

#### Сенсорный экран (XPT2046)
- **CS:** D4
- **IRQ:** D3

#### TFT дисплей (Waveshare ILI9486)
- Подключается по SPI (стандартные пины Arduino)

## Управление

### ИК-пульт (21 кнопка)

| Кнопка | Функция |
|--------|---------|
| ▶/⏸ | Play/Pause |
| ⏭️ / CH+ | Следующий трек |
| ⏮️ / CH- | Предыдущий трек |
| VOL+ | Увеличить громкость |
| VOL- | Уменьшить громкость |
| 0-9 | Набор номера трека |
| CH | Воспроизвести набранный трек |
| EQ | Сбросить набранный номер |

### Тачскрин

- **Касание экрана** - Play/Pause

## Сборка и прошивка

### Требования

- [PlatformIO](https://platformio.org/) или Arduino IDE
- Библиотеки (устанавливаются автоматически через PlatformIO):
  - Adafruit GFX Library
  - Waveshare ILI9486
  - XPT2046_Touchscreen
  - DFRobotDFPlayerMini
  - iarduino_IR
  - Unity (для тестов)

### Компиляция и загрузка

```bash
# Сборка проекта
pio run

# Загрузка на Arduino
pio run --target upload

# Загрузка с указанием порта
pio run --target upload --upload-port /dev/cu.usbmodem2101

# Мониторинг Serial порта
pio device monitor
```

### Тестирование

Проект включает unit-тесты для проверки вспомогательных функций:

```bash
# Запустить все тесты на Arduino
pio test -e uno

# Запустить с указанием порта
pio test -e uno --upload-port /dev/cu.usbmodem2101

# Запустить конкретный тест
pio test -e uno -f test_helpers
```

**Тестируемые компоненты:**
- ✅ `mapLong()` - маппинг координат тачскрина (4 теста)
- ✅ `fmtMMSS()` - форматирование времени MM:SS (4 теста)
- ✅ `clampTrack()` - ограничение номера трека (4 теста)
- ✅ `nextTrack()` - переключение на следующий трек (3 теста)
- ✅ `prevTrack()` - переключение на предыдущий трек (3 теста)
- ✅ `digitFromCode()` - парсинг IR кодов цифр (2 теста)

**Всего: 20 unit-тестов**

### Подготовка SD-карты

1. Создайте папку `/MP3` в корне SD-карты
2. Положите MP3-файлы с именами: `0001.mp3`, `0002.mp3`, `0003.mp3` и т.д.
3. Вставьте карту в DFPlayer Mini

**Примечание:** SD-карта должна быть в формате FAT32 (обычно карты до 32GB уже отформатированы в FAT32)

## Калибровка

### Тачскрин

В файле `src/sketch_ir_mp3.ino` настройте параметры калибровки:

```cpp
#define SWAP_XY   true
#define INVERT_X  true
#define INVERT_Y  true

#define RAW_X_LEFT    200
#define RAW_X_RIGHT  3900
#define RAW_Y_TOP     200
#define RAW_Y_BOTTOM 3900

#define ROTATION_TFT  1
#define ROTATION_TS   0
```

### ИК-коды

Если используется другой пульт, замените коды в секции:

```cpp
#define IR_CH_MINUS    0xFFA25D
#define IR_CH          0xFF629D
// ... и т.д.
```

Запустите проект и посмотрите на экран - там отображаются полученные IR-коды.

## Структура проекта

```
arduino_mp3_player/
├── src/
│   └── sketch_ir_mp3.ino    # Основной код (471 строка)
├── lib/
│   └── README.md             # Документация библиотек
├── test/
│   └── test_helpers.cpp      # Unit-тесты (20 тестов)
├── platformio.ini            # Конфигурация PlatformIO
├── AGENTS.md                 # Руководство для coding агентов
└── README.md                 # Этот файл
```

## Технические детали

### Использование памяти

- **RAM:** ~58% (1190 байт из 2048)
- **Flash:** ~76% (24462 байт из 32256)

### Особенности реализации

- **Синхронизация таймера** - время начинает отсчитываться только при реальном воспроизведении через BUSY пин
- **Без мерцания** - обновление экрана только при изменении секунды
- **Плавная анимация** - прогресс-бар обновляется каждую секунду
- **Неблокирующий код** - использование `millis()` вместо `delay()`

## Лицензия

MIT License

## Автор

Разработано с использованием PlatformIO и библиотек Arduino.

## Ссылки

### Документация
- [PlatformIO Documentation](https://docs.platformio.org)
- [Arduino Reference](https://www.arduino.cc/reference/en/)

### Железо и библиотеки
- [Waveshare ILI9486 Display](https://github.com/waveshare/Waveshare_ILI9486) - официальная библиотека дисплея
- [Waveshare LCD Wiki](https://www.waveshare.com/wiki/3.5inch_RPi_LCD_(A)) - документация дисплея 3.5"
- [XPT2046 Touchscreen](https://github.com/waveshare/XPT2046_Touchscreen_Arduino_Library) - официальная библиотека тачскрина
- [DFPlayer Mini Wiki](https://wiki.iarduino.ru/page/trema_mp3_player/) - руководство по MP3 модулю
- [iarduino IR RX Documentation](https://iarduino.ru/file/257.html) - документация ИК-приёмника
