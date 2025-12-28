/*
 * FX_simple.h - Simplified WLED Effects for Standalone Use
 *
 * Extracted from WLED FX.h/FX.cpp for use without full WLED framework
 * Simplified Segment class with only essential features
 */

#ifndef FX_SIMPLE_H
#define FX_SIMPLE_H

#include <Arduino.h>
#include <FastLED.h>

// ============== Configuration ==============
#define MAX_NUM_SEGMENTS 4
#define NUM_COLORS 3
#define FRAMETIME 16
#define DEFAULT_SPEED 128
#define DEFAULT_INTENSITY 128

// ============== Color Macros ==============
#ifndef RGBW32
#define RGBW32(r, g, b, w)                                                     \
  (uint32_t((byte(w) << 24) | (byte(r) << 16) | (byte(g) << 8) | (byte(b))))
#endif

#define R(c) ((c >> 16) & 0xFF)
#define G(c) ((c >> 8) & 0xFF)
#define B(c) (c & 0xFF)
#define W(c) ((c >> 24) & 0xFF)

// ============== Common Colors ==============
#define COL_BLACK 0x000000
#define COL_WHITE 0xFFFFFF
#define COL_RED 0xFF0000
#define COL_GREEN 0x00FF00
#define COL_BLUE 0x0000FF
#define COL_YELLOW 0xFFFF00
#define COL_CYAN 0x00FFFF
#define COL_MAGENTA 0xFF00FF
#define COL_ORANGE 0xFF8000
#define COL_PURPLE 0x800080

// ============== Effect Mode IDs ==============
// Basic Effects (0-25)
#define FX_MODE_STATIC 0
#define FX_MODE_BLINK 1
#define FX_MODE_BREATH 2
#define FX_MODE_COLOR_WIPE 3
#define FX_MODE_COLOR_WIPE_RANDOM 4
#define FX_MODE_RANDOM_COLOR 5
#define FX_MODE_COLOR_SWEEP 6
#define FX_MODE_DYNAMIC 7
#define FX_MODE_RAINBOW 8
#define FX_MODE_RAINBOW_CYCLE 9
#define FX_MODE_SCAN 10
#define FX_MODE_DUAL_SCAN 11
#define FX_MODE_FADE 12
#define FX_MODE_THEATER_CHASE 13
#define FX_MODE_THEATER_CHASE_RAINBOW 14
#define FX_MODE_RUNNING_LIGHTS 15
#define FX_MODE_SAW 16
#define FX_MODE_TWINKLE 17
#define FX_MODE_DISSOLVE 18
#define FX_MODE_DISSOLVE_RANDOM 19
#define FX_MODE_SPARKLE 20
#define FX_MODE_FLASH_SPARKLE 21
#define FX_MODE_HYPER_SPARKLE 22
#define FX_MODE_STROBE 23
#define FX_MODE_STROBE_RAINBOW 24
#define FX_MODE_MULTI_STROBE 25

// Chase & Color Effects (26-50)
#define FX_MODE_BLINK_RAINBOW 26
#define FX_MODE_ANDROID 27
#define FX_MODE_CHASE_COLOR 28
#define FX_MODE_CHASE_RANDOM 29
#define FX_MODE_CHASE_RAINBOW 30
#define FX_MODE_CHASE_FLASH 31
#define FX_MODE_CHASE_FLASH_RANDOM 32
#define FX_MODE_CHASE_RAINBOW_WHITE 33
#define FX_MODE_COLORFUL 34
#define FX_MODE_TRAFFIC_LIGHT 35
#define FX_MODE_COLOR_SWEEP_RANDOM 36
#define FX_MODE_RUNNING_COLOR 37
#define FX_MODE_AURORA 38
#define FX_MODE_RUNNING_RANDOM 39
#define FX_MODE_LARSON_SCANNER 40
#define FX_MODE_COMET 41
#define FX_MODE_FIREWORKS 42
#define FX_MODE_RAIN 43
#define FX_MODE_FIRE_FLICKER 45
#define FX_MODE_GRADIENT 46
#define FX_MODE_LOADING 47

// Special Effects (50-80)
#define FX_MODE_FAIRY 49
#define FX_MODE_TWO_DOTS 50
#define FX_MODE_RUNNING_DUAL 52
#define FX_MODE_TRICOLOR_CHASE 54
#define FX_MODE_LIGHTNING 57
#define FX_MODE_MULTI_COMET 59
#define FX_MODE_OSCILLATE 62
#define FX_MODE_PRIDE_2015 63
#define FX_MODE_JUGGLE 64
#define FX_MODE_PALETTE 65
#define FX_MODE_FIRE_2012 66
#define FX_MODE_COLORWAVES 67
#define FX_MODE_BPM 68
#define FX_MODE_METEOR 76
#define FX_MODE_METEOR_SMOOTH 77
#define FX_MODE_RIPPLE 79
#define FX_MODE_TWINKLEFOX 80
#define FX_MODE_GLITTER 87
#define FX_MODE_CANDLE 88
#define FX_MODE_STARBURST 89
#define FX_MODE_BOUNCINGBALLS 91
#define FX_MODE_SINELON 92
#define FX_MODE_POPCORN 95
#define FX_MODE_DRIP 96
#define FX_MODE_PLASMA 97
#define FX_MODE_HEARTBEAT 100
#define FX_MODE_PACIFICA 101

// Total modes we support
#define FX_MODE_COUNT 102

// ============== Simplified Segment Class ==============
class Segment {
public:
  // LED settings
  CRGB *leds;       // Pointer to LED array
  uint16_t numLeds; // Number of LEDs in this segment

  // Effect parameters
  uint8_t mode;      // Current effect mode
  uint8_t speed;     // Effect speed (0-255)
  uint8_t intensity; // Effect intensity (0-255)
  uint8_t palette;   // Palette index

  // Colors
  uint32_t colors[NUM_COLORS]; // [0]=primary, [1]=secondary, [2]=tertiary

  // Runtime state
  uint32_t step;           // Step counter for effects
  uint32_t call;           // Call counter
  uint16_t aux0;           // Auxiliary variable 0
  uint16_t aux1;           // Auxiliary variable 1
  unsigned long next_time; // Next update time

  // Options
  bool on;      // Segment on/off
  bool reverse; // Reverse direction
  bool mirror;  // Mirror effect

  // Effect data storage
  uint8_t *data;    // Dynamic data buffer
  uint16_t dataLen; // Data buffer length

  // Constructor
  Segment()
      : leds(nullptr), numLeds(0), mode(0), speed(DEFAULT_SPEED),
        intensity(DEFAULT_INTENSITY), palette(0), step(0), call(0), aux0(0),
        aux1(0), next_time(0), on(true), reverse(false), mirror(false),
        data(nullptr), dataLen(0) {
    colors[0] = COL_ORANGE;
    colors[1] = COL_BLACK;
    colors[2] = COL_BLACK;
  }

  // Initialize segment with LED array
  void init(CRGB *ledArray, uint16_t count) {
    leds = ledArray;
    numLeds = count;
  }

  // Allocate effect data
  bool allocateData(size_t len) {
    if (data && dataLen >= len)
      return true;
    deallocateData();
    data = new uint8_t[len];
    if (data) {
      dataLen = len;
      memset(data, 0, len);
      return true;
    }
    return false;
  }

  void deallocateData() {
    if (data) {
      delete[] data;
      data = nullptr;
      dataLen = 0;
    }
  }

  // Get segment length
  uint16_t length() const { return numLeds; }

  // Set pixel color
  void setPixelColor(int i, uint32_t c) {
    if (i < 0 || i >= numLeds || !leds)
      return;
    int idx = reverse ? (numLeds - 1 - i) : i;
    leds[idx] = CRGB(R(c), G(c), B(c));
    if (mirror && idx != numLeds - 1 - idx) {
      leds[numLeds - 1 - idx] = leds[idx];
    }
  }

  void setPixelColor(int i, CRGB c) {
    setPixelColor(i, RGBW32(c.r, c.g, c.b, 0));
  }

  // Get pixel color
  uint32_t getPixelColor(int i) const {
    if (i < 0 || i >= numLeds || !leds)
      return 0;
    int idx = reverse ? (numLeds - 1 - i) : i;
    return RGBW32(leds[idx].r, leds[idx].g, leds[idx].b, 0);
  }

  // Fill all with color
  void fill(uint32_t c) {
    for (int i = 0; i < numLeds; i++) {
      setPixelColor(i, c);
    }
  }

  // Fade all pixels
  void fade_out(uint8_t rate) {
    for (int i = 0; i < numLeds; i++) {
      if (leds)
        leds[i].nscale8(255 - rate);
    }
  }

  void fadeToBlackBy(uint8_t fadeBy) {
    if (leds)
      ::fadeToBlackBy(leds, numLeds, fadeBy);
  }

  // Blend pixel color
  void blendPixelColor(int i, uint32_t c, uint8_t blend) {
    uint32_t current = getPixelColor(i);
    setPixelColor(i, color_blend(current, c, blend));
  }

  // Color wheel (HSV based)
  uint32_t color_wheel(uint8_t pos) const {
    CHSV hsv(pos, 255, 255);
    CRGB rgb;
    hsv2rgb_rainbow(hsv, rgb);
    return RGBW32(rgb.r, rgb.g, rgb.b, 0);
  }

  // Get color from palette
  uint32_t color_from_palette(uint16_t i, bool mapping, bool wrap, uint8_t mcol,
                              uint8_t pbri = 255) const {
    uint8_t paletteIndex = cycleIndex(i);
    CRGB c = ColorFromPalette(getCurrentPalette(), paletteIndex, pbri);
    return RGBW32(c.r, c.g, c.b, 0);
  }

  // Helper to cycle through palette
  uint8_t cycleIndex(uint16_t i) const { return (i * 256 / numLeds); }

  // Color blend helper
  static uint32_t color_blend(uint32_t c1, uint32_t c2, uint8_t blend) {
    if (blend == 0)
      return c1;
    if (blend == 255)
      return c2;
    uint8_t r = R(c1) + ((R(c2) - R(c1)) * blend / 255);
    uint8_t g = G(c1) + ((G(c2) - G(c1)) * blend / 255);
    uint8_t b = B(c1) + ((B(c2) - B(c1)) * blend / 255);
    return RGBW32(r, g, b, 0);
  }

  // Current palette
  static CRGBPalette16 currentPalette;
  static const CRGBPalette16 &getCurrentPalette() { return currentPalette; }
  static void setPalette(uint8_t index);
};

// ============== WS2812FX Simplified Class ==============
class WS2812FX_Simple {
public:
  Segment segments[MAX_NUM_SEGMENTS];
  uint8_t numSegments;
  uint8_t currentSegment;
  uint16_t virtualLength;
  unsigned long now;

  WS2812FX_Simple()
      : numSegments(0), currentSegment(0), virtualLength(0), now(0) {}

  // Add a segment
  uint8_t addSegment(CRGB *leds, uint16_t count) {
    if (numSegments >= MAX_NUM_SEGMENTS)
      return 255;
    segments[numSegments].init(leds, count);
    return numSegments++;
  }

  // Get segment
  Segment &getSegment(uint8_t id) {
    if (id < numSegments)
      return segments[id];
    return segments[0];
  }

  // Set current segment for effect
  void setCurrentSegment(uint8_t id) {
    if (id < numSegments) {
      currentSegment = id;
      virtualLength = segments[id].numLeds;
    }
  }

  // Get current segment
  Segment &getCurrentSegment() { return segments[currentSegment]; }

  uint16_t getFrameTime() const { return FRAMETIME; }
  uint8_t getMaxSegments() const { return MAX_NUM_SEGMENTS; }
  uint8_t getCurrSegmentId() const { return currentSegment; }
  bool isOffRefreshRequired() const { return false; }

  // Get segment color
  uint32_t segColor(uint8_t slot) const {
    if (slot >= NUM_COLORS)
      return 0;
    return segments[currentSegment].colors[slot];
  }

  // Run effect on current segment
  void service();

  // Update timing
  void updateNow() { now = millis(); }
};

// Global instance
extern WS2812FX_Simple strip;

// Macros for WLED compatibility
#define SEGMENT strip.getCurrentSegment()
#define SEGENV strip.getCurrentSegment()
#define SEGLEN strip.virtualLength
#define SEGCOLOR(x) strip.segColor(x)
#define SEGPALETTE Segment::getCurrentPalette()

// ============== Effect Function Declarations ==============
uint16_t mode_static();
uint16_t mode_blink();
uint16_t mode_breath();
uint16_t mode_fade();
uint16_t mode_rainbow();
uint16_t mode_rainbow_cycle();
uint16_t mode_scan();
uint16_t mode_theater_chase();
uint16_t mode_running_lights();
uint16_t mode_twinkle();
uint16_t mode_sparkle();
uint16_t mode_strobe();
uint16_t mode_color_wipe();
uint16_t mode_chase_rainbow();
uint16_t mode_fire_2012();
uint16_t mode_meteor();
uint16_t mode_meteor_smooth();
uint16_t mode_larson_scanner();
uint16_t mode_comet();
uint16_t mode_juggle();
uint16_t mode_palette();
uint16_t mode_colorwaves();
uint16_t mode_bpm();
uint16_t mode_glitter();
uint16_t mode_sinelon();
uint16_t mode_police();
uint16_t mode_dissolve();

// Effect runner - call this with mode ID to run effect
uint16_t runEffect(uint8_t mode);

#endif // FX_SIMPLE_H
