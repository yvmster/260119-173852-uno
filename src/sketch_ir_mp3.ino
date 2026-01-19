#include <SPI.h>
#include <Wire.h>
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Waveshare_ILI9486.h>
#include <XPT2046_Touchscreen.h>

#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>     // как в iarduino примерах DFPlayer  [oai_citation:4‡wiki.iarduino.ru](https://wiki.iarduino.ru/page/trema_mp3_player/)
#include <iarduino_IR_RX.h>         // iarduino IR RX  [oai_citation:5‡iarduino.ru](https://iarduino.ru/file/257.html?utm_source=chatgpt.com)

// =========================
// Trema Set Shield wiring (your setup)
// =========================

// Section 4 bottom: A1 G V 2 A2
#define MP3_SS_RX     A1   // Arduino RX  <- MP3 TX
#define MP3_SS_TX     A2   // Arduino TX  -> MP3 RX
#define MP3_BUSY_PIN  2    // Arduino D2  <- MP3 P (BUSY)


// Section 6 bottom pins: 4 / G / V / A3 / 5   [oai_citation:8‡iarduino.ru](https://iarduino.ru/img/upload/6966fa2dc3e9da1f5a64f1f66a82ab9d.jpg)
#define IR_PIN        A3

// Touch pins (as you already have)
#define TP_CS_PIN     4
#define TP_IRQ_PIN    3

// =========================
// TOUCH CALIBRATION (your values)
// =========================
#define SWAP_XY   true
#define INVERT_X  true
#define INVERT_Y  true

#define RAW_X_LEFT    200
#define RAW_X_RIGHT  3900
#define RAW_Y_TOP     200
#define RAW_Y_BOTTOM 3900

#define ROTATION_TFT  1
#define ROTATION_TS   0

// =========================
// COLORS (RGB565)
// =========================
#define C_BLACK   0x0000
#define C_WHITE   0xFFFF
#define C_DGRAY   0x4208
#define C_PANEL   0x18E3
#define C_ACCENT  0x07FF
#define C_RED     0xF800
#define C_GRAY    0x8410

// =========================
// IR codes (typical iarduino 21-key remote)
// If your codes differ -> look at "IR: 0x........" on screen and replace.
// =========================
#define IR_CH_MINUS    0xFFA25D
#define IR_CH          0xFF629D
#define IR_CH_PLUS     0xFFE21D

#define IR_PREV        0xFF22DD
#define IR_NEXT        0xFF02FD
#define IR_PLAYPAUSE   0xFFC23D

#define IR_VOL_MINUS   0xFFE01F
#define IR_VOL_PLUS    0xFFA857
#define IR_EQ          0xFF906F

#define IR_0           0xFF6897
#define IR_1           0xFF30CF
#define IR_2           0xFF18E7
#define IR_3           0xFF7A85
#define IR_4           0xFF10EF
#define IR_5           0xFF38C7
#define IR_6           0xFF5AA5
#define IR_7           0xFF42BD
#define IR_8           0xFF4AB5
#define IR_9           0xFF52AD

// =========================
// Objects
// =========================
Waveshare_ILI9486 tft;
XPT2046_Touchscreen ts(TP_CS_PIN, TP_IRQ_PIN);

iarduino_IR_RX IR(IR_PIN);

SoftwareSerial mp3Serial(MP3_SS_RX, MP3_SS_TX);
DFRobotDFPlayerMini mp3;

// =========================
// Track titles (OPTIONAL)
// If you want real names on screen, fill this list in the same order as track numbers.
// Index 1..N, [0] unused.
// =========================
// const char* TRACK_TITLES[] = {
//   "", "Cannibal Corpse - I Will Kill You", "Nile - Call to Destruction"
// };
// static const uint16_t TRACK_TITLES_COUNT = sizeof(TRACK_TITLES)/sizeof(TRACK_TITLES[0]);

// =========================
// UI / state
// =========================
static uint16_t totalTracks = 0;
static uint16_t currentTrack = 1;

static uint8_t volumeLevel = 18;   // 0..30 (DFPlayer)
static bool paused = false;

static bool lastBusyPlaying = false;

static uint32_t trackStartMs = 0;
static uint32_t pauseStartMs = 0;
static uint32_t pausedAccumMs = 0;

static uint16_t irNumber = 0;
static uint32_t irNumberLastMs = 0;

static uint32_t lastPollMs = 0;
static uint32_t lastDisplayedSec = 0;  // for reducing flicker

static uint32_t lastIrCode = 0;

// =========================
// Helpers
// =========================
static inline long mapLong(long v, long in0, long in1, long out0, long out1) {
  if (in0 == in1) return out0;
  return (v - in0) * (out1 - out0) / (in1 - in0) + out0;
}

static void rawToScreen(int16_t rx, int16_t ry, int16_t &sx, int16_t &sy) {
  int16_t rawX = SWAP_XY ? ry : rx;
  int16_t rawY = SWAP_XY ? rx : ry;

  sx = (int16_t)mapLong(rawX, RAW_X_LEFT, RAW_X_RIGHT, 0, tft.width()  - 1);
  sy = (int16_t)mapLong(rawY, RAW_Y_TOP,  RAW_Y_BOTTOM, 0, tft.height() - 1);

  if (INVERT_X) sx = (tft.width()  - 1) - sx;
  if (INVERT_Y) sy = (tft.height() - 1) - sy;

  sx = constrain(sx, 0, tft.width()  - 1);
  sy = constrain(sy, 0, tft.height() - 1);
}

static void fmtMMSS(uint32_t ms, char out[16]) {
  uint32_t sec = ms / 1000UL;
  uint32_t mm = sec / 60UL;
  uint32_t ss = sec % 60UL;
  sprintf(out, "%lu:%02lu", (unsigned long)mm, (unsigned long)ss);
}

static bool isBusyPlaying() {
  // MP3 "P": LOW=playing, HIGH=stopped/paused  [oai_citation:9‡wiki.iarduino.ru](https://wiki.iarduino.ru/page/trema_mp3_player/)
  return (digitalRead(MP3_BUSY_PIN) == LOW);
}

static uint32_t elapsedMs() {
  if (trackStartMs == 0) return 0;
  uint32_t baseNow = paused ? pauseStartMs : millis();
  return (baseNow - trackStartMs - pausedAccumMs);
}



static void clampTrack() {
  if (totalTracks == 0) return;
  if (currentTrack < 1) currentTrack = 1;
  if (currentTrack > totalTracks) currentTrack = totalTracks;
}

static void playTrack(uint16_t n) {
  currentTrack = n;
  clampTrack();
  paused = false;
  trackStartMs = 0;  // reset timer, will start when playback actually begins
  pausedAccumMs = 0;
  pauseStartMs = 0;
  lastDisplayedSec = 0;

  // Recommended: store tracks in /MP3 with numeric names (001.. etc)  [oai_citation:10‡wiki.iarduino.ru](https://wiki.iarduino.ru/page/trema_mp3_player/)
  mp3.playMp3Folder(currentTrack);
}

static void nextTrack() {
  if (totalTracks == 0) return;
  uint16_t n = currentTrack + 1;
  if (n > totalTracks) n = 1;
  playTrack(n);
}

static void prevTrack() {
  if (totalTracks == 0) return;
  uint16_t n = (currentTrack <= 1) ? totalTracks : (currentTrack - 1);
  playTrack(n);
}

static void togglePause() {
  if (paused) {
    paused = false;
    pausedAccumMs += (millis() - pauseStartMs);
    mp3.start();
  } else {
    paused = true;
    pauseStartMs = millis();
    mp3.pause();
  }
}

static void setVolume(int v) {
  if (v < 0) v = 0;
  if (v > 30) v = 30;
  volumeLevel = (uint8_t)v;
  mp3.volume(volumeLevel);
}

// =========================
// UI drawing
// =========================
static void drawHeader() {
  tft.fillRect(0, 0, tft.width(), 48, C_PANEL);
  tft.setTextSize(2);
  tft.setTextColor(C_WHITE, C_PANEL);
  tft.setCursor(10, 14);
  tft.print("MP3 PLAYER (IR)");

  tft.setCursor(tft.width() - 130, 14);
  tft.print("VOL:");
  tft.print(volumeLevel);
}

static void drawTrackLine() {
  tft.fillRect(0, 52, tft.width(), 60, C_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(C_WHITE, C_BLACK);
  tft.setCursor(10, 58);

  char nameBuf[40];
  sprintf(nameBuf, "Track %04u", (unsigned)currentTrack);

  // Optional human titles:
  // if (currentTrack < TRACK_TITLES_COUNT && TRACK_TITLES[currentTrack] && TRACK_TITLES[currentTrack][0]) {
  //   snprintf(nameBuf, sizeof(nameBuf), "%04u: %s", (unsigned)currentTrack, TRACK_TITLES[currentTrack]);
  // }

  tft.print(nameBuf);

  tft.setCursor(10, 84);
  tft.setTextColor(C_GRAY, C_BLACK);
  tft.print("Total: ");
  tft.print(totalTracks);
}

static void drawTimeLine() {
  tft.fillRect(0, 120, tft.width(), 100, C_BLACK);

  uint32_t elapsed = elapsedMs();
  char tbuf[16];
  fmtMMSS(elapsed, tbuf);

  // elapsed time
  tft.setTextSize(5);
  tft.setTextColor(paused ? C_RED : C_ACCENT, C_BLACK);
  int16_t x1,y1; uint16_t tw,th;
  tft.getTextBounds(tbuf, 0, 0, &x1, &y1, &tw, &th);
  tft.setCursor((tft.width() - (int16_t)tw)/2, 130);
  tft.print(tbuf);

  // status
  tft.setTextSize(2);
  tft.setTextColor(C_WHITE, C_BLACK);
  tft.setCursor(10, 185);
  tft.print(paused ? "PAUSED" : (isBusyPlaying() ? "PLAYING" : "STOPPED"));

  // progress bar (shows elapsed time visually)
  const int16_t barX = 10;
  const int16_t barY = 210;
  const int16_t barW = tft.width() - 20;
  const int16_t barH = 8;

  // bar background
  tft.drawRect(barX, barY, barW, barH, C_DGRAY);
  tft.fillRect(barX + 1, barY + 1, barW - 2, barH - 2, C_BLACK);

  // progress fill - show elapsed time as animated bar
  if (elapsed > 0 && isBusyPlaying()) {
    // simple animation: bar grows based on elapsed seconds, wraps every 60 seconds
    uint32_t sec = elapsed / 1000UL;
    uint32_t wrappedSec = sec % 60;
    int16_t fillW = (int16_t)((uint32_t)(barW - 2) * wrappedSec / 60);
    if (fillW > 0) {
      tft.fillRect(barX + 1, barY + 1, fillW, barH - 2, paused ? C_RED : C_ACCENT);
    }
  }
}

static void drawIrLine() {
  tft.fillRect(0, tft.height() - 28, tft.width(), 28, C_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(C_GRAY, C_BLACK);
  tft.setCursor(10, tft.height() - 22);

  tft.print("IR: 0x");
  tft.print(lastIrCode, HEX);

  tft.setCursor(tft.width() - 140, tft.height() - 22);
  tft.print("NUM:");
  tft.print(irNumber);
}

static void redrawAll() {
  tft.fillScreen(C_BLACK);
  drawHeader();
  drawTrackLine();
  drawTimeLine();
  drawIrLine();
}

// =========================
// IR handling
// =========================
static int digitFromCode(uint32_t code) {
  switch (code) {
    case IR_0: return 0; case IR_1: return 1; case IR_2: return 2; case IR_3: return 3; case IR_4: return 4;
    case IR_5: return 5; case IR_6: return 6; case IR_7: return 7; case IR_8: return 8; case IR_9: return 9;
    default: return -1;
  }
}

static void handleIR() {
  if (!IR.check(true)) return;

  uint32_t code = IR.data;
  bool pressed = IR.key_press;
  lastIrCode = code;
  drawIrLine();

  if (!pressed) return;

  // digits => direct track number buffer
  int d = digitFromCode(code);
  if (d >= 0) {
    uint32_t now = millis();
    if (now - irNumberLastMs > 5000) irNumber = 0;
    irNumberLastMs = now;

    uint32_t nextVal = (uint32_t)irNumber * 10UL + (uint32_t)d;
    if (nextVal > 9999) nextVal = 9999;
    irNumber = (uint16_t)nextVal;

    drawIrLine();
    return;
  }

  // actions
  if (code == IR_PLAYPAUSE) { togglePause(); drawTimeLine(); return; }
  if (code == IR_NEXT || code == IR_CH_PLUS) { nextTrack(); redrawAll(); return; }
  if (code == IR_PREV || code == IR_CH_MINUS) { prevTrack(); redrawAll(); return; }

  if (code == IR_VOL_PLUS) { setVolume((int)volumeLevel + 1); drawHeader(); return; }
  if (code == IR_VOL_MINUS) { setVolume((int)volumeLevel - 1); drawHeader(); return; }

  if (code == IR_EQ) { irNumber = 0; drawIrLine(); return; }

  // Play entered number by CH
  if (code == IR_CH) {
    if (irNumber > 0) {
      playTrack(irNumber);
      irNumber = 0;
      redrawAll();
    }
    return;
  }
}

// =========================
// Touch (optional): tap toggles pause
// =========================
static void handleTouch() {
  if (!ts.touched()) return;
  TS_Point p = ts.getPoint();

  int16_t x,y;
  rawToScreen((int16_t)p.x, (int16_t)p.y, x, y);
  (void)x; (void)y;

  togglePause();
  drawTimeLine();

  while (ts.touched()) delay(10);
  delay(60);
}

// =========================
// Setup / loop
// =========================
void setup() {
  Serial.begin(115200);

  SPI.begin();
  Wire.begin();

  tft.begin();
  tft.setRotation(ROTATION_TFT);

  ts.begin();
  ts.setRotation(ROTATION_TS);

  pinMode(MP3_BUSY_PIN, INPUT_PULLUP);

  IR.begin();

  // MP3 init (DFPlayer)
  mp3Serial.begin(9600);                                  // iarduino example uses 9600  [oai_citation:11‡wiki.iarduino.ru](https://wiki.iarduino.ru/page/trema_mp3_player/)
  if (!mp3.begin(mp3Serial)) {
    tft.fillScreen(C_BLACK);
    tft.setTextSize(2);
    tft.setTextColor(C_RED, C_BLACK);
    tft.setCursor(10, 50);
    tft.print("DFPlayer init FAIL");
    tft.setCursor(10, 80);
    tft.print("Check wiring / SD card");
    while (true) delay(100);
  }

  mp3.setTimeOut(500);
  setVolume(volumeLevel);

  // total tracks (may take a moment depending on SD)
  totalTracks = (uint16_t)mp3.readFileCounts();           // total count on storage
  if (totalTracks == 0) totalTracks = 1;

  playTrack(1);

  lastBusyPlaying = isBusyPlaying();

  redrawAll();
}

void loop() {
  handleIR();
  handleTouch();

  // detect track end via BUSY pin transition (LOW->HIGH)  [oai_citation:12‡wiki.iarduino.ru](https://wiki.iarduino.ru/page/trema_mp3_player/)
  uint32_t now = millis();
  if (now - lastPollMs >= 100) {
    lastPollMs = now;

    bool playing = isBusyPlaying();
    
    // start timer when playback actually begins
    if (!paused && playing && trackStartMs == 0) {
      trackStartMs = millis();
    }
    
    if (!paused && lastBusyPlaying && !playing) {
      // finished -> auto next
      nextTrack();
      redrawAll();
    }
    lastBusyPlaying = playing;
  }

  // UI refresh (elapsed time) - update only once per second to reduce flicker
  uint32_t currentSec = elapsedMs() / 1000UL;
  if (currentSec != lastDisplayedSec) {
    lastDisplayedSec = currentSec;
    drawTimeLine();
  }
}