/*
 * wled.h - Minimal stub for standalone WLED effects
 * This file provides the minimum definitions needed to use WLED effects
 * standalone
 */

#ifndef WLED_H
#define WLED_H

#include <Arduino.h>
#include <FastLED.h>

// ============== Basic Types ==============
typedef uint8_t byte;

// ============== WLED Version Stub ==============
#define WLED_VERSION "standalone"

// ============== Memory macros ==============
#ifndef PROGMEM
#define PROGMEM
#endif

#ifndef PSTR
#define PSTR(x) x
#endif

// ============== Math helpers ==============
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

// ============== Color macros ==============
#ifndef RGBW32
#define RGBW32(r, g, b, w)                                                     \
  (uint32_t((byte(w) << 24) | (byte(r) << 16) | (byte(g) << 8) | (byte(b))))
#endif

#define R(c) ((c >> 16) & 0xFF)
#define G(c) ((c >> 8) & 0xFF)
#define B(c) (c & 0xFF)
#define W(c) ((c >> 24) & 0xFF)

// ============== Timing ==============
#define FRAMETIME 16 // ~60fps
#define WLED_FPS 60

// ============== Segment Options ==============
#define SEGMENT_ON 0x0004
#define SELECTED 0x0001
#define MIRROR 0x0008
#define REVERSE 0x0002

// ============== Common Colors ==============
#define BLACK (uint32_t)0x000000
#define WHITE (uint32_t)0xFFFFFF
#define RED (uint32_t)0xFF0000
#define GREEN (uint32_t)0x00FF00
#define BLUE (uint32_t)0x0000FF
#define YELLOW (uint32_t)0xFFFF00
#define CYAN (uint32_t)0x00FFFF
#define MAGENTA (uint32_t)0xFF00FF
#define ORANGE (uint32_t)0xFF8000
#define PINK (uint32_t)0xFF1493
#define PURPLE (uint32_t)0x800080

// ============== Forward declarations ==============
class WS2812FX;
struct Segment;

// ============== Stub functions ==============
inline uint8_t sin8_t(uint8_t x) { return sin8(x); }
inline uint8_t cos8_t(uint8_t x) { return cos8(x); }
inline int16_t sin16_t(uint16_t x) { return sin16(x); }
inline int16_t cos16_t(uint16_t x) { return cos16(x); }

inline uint8_t get_random_wheel_index(uint8_t pos) {
  uint8_t r = random8();
  return (pos + r) % 256;
}

// ============== Blend functions ==============
inline uint32_t color_blend(uint32_t c1, uint32_t c2, uint8_t blend) {
  if (blend == 0)
    return c1;
  if (blend == 255)
    return c2;

  uint8_t r1 = R(c1), g1 = G(c1), b1 = B(c1);
  uint8_t r2 = R(c2), g2 = G(c2), b2 = B(c2);

  uint8_t r = r1 + ((r2 - r1) * blend / 255);
  uint8_t g = g1 + ((g2 - g1) * blend / 255);
  uint8_t b = b1 + ((b2 - b1) * blend / 255);

  return RGBW32(r, g, b, 0);
}

inline uint32_t color_add(uint32_t c1, uint32_t c2, bool fast = false) {
  uint16_t r = R(c1) + R(c2);
  uint16_t g = G(c1) + G(c2);
  uint16_t b = B(c1) + B(c2);
  if (r > 255)
    r = 255;
  if (g > 255)
    g = 255;
  if (b > 255)
    b = 255;
  return RGBW32(r, g, b, 0);
}

inline uint32_t color_fade(uint32_t c, uint8_t fade, bool linear = false) {
  uint8_t r = (R(c) * fade) >> 8;
  uint8_t g = (G(c) * fade) >> 8;
  uint8_t b = (B(c) * fade) >> 8;
  return RGBW32(r, g, b, 0);
}

// ============== Usermods stub ==============
typedef struct {
  void *data;
  uint8_t type;
} um_data_t;

class UsermodManager_t {
public:
  static bool getUMData(um_data_t **data, uint8_t id) { return false; }
};
extern UsermodManager_t UsermodManager;

inline um_data_t *simulateSound(uint8_t sim) { return nullptr; }

#define USERMOD_ID_AUDIOREACTIVE 0

// ============== Include other headers ==============
#include "FX.h"
#include "const.h"


// ============== Global strip object ==============
extern WS2812FX strip;

#endif // WLED_H
