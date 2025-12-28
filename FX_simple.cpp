/*
 * FX_simple.cpp - Simplified WLED Effects Implementation
 *
 * Effect functions extracted and adapted from WLED FX.cpp
 * Works standalone with FastLED library
 */

#include "FX_simple.h"

// ============== Global Instances ==============
WS2812FX_Simple strip;
CRGBPalette16 Segment::currentPalette = RainbowColors_p;

// ============== Palette Setup ==============
void Segment::setPalette(uint8_t index) {
  switch (index) {
  case 0:
    currentPalette = RainbowColors_p;
    break;
  case 1:
    currentPalette = RainbowStripeColors_p;
    break;
  case 2:
    currentPalette = CloudColors_p;
    break;
  case 3:
    currentPalette = PartyColors_p;
    break;
  case 4:
    currentPalette = LavaColors_p;
    break;
  case 5:
    currentPalette = OceanColors_p;
    break;
  case 6:
    currentPalette = ForestColors_p;
    break;
  case 7:
    currentPalette = HeatColors_p;
    break;
  default:
    currentPalette = RainbowColors_p;
    break;
  }
}

// ============== Utility Functions ==============
uint16_t triwave16(uint16_t in) {
  if (in < 0x8000)
    return in * 2;
  return 0xFFFF - (in - 0x8000) * 2;
}

uint8_t sin_gap(uint16_t in) {
  if (in & 0x100)
    return 0;
  return sin8(in + 192);
}

// ============== Effect: Static ==============
uint16_t mode_static() {
  SEGMENT.fill(SEGCOLOR(0));
  return 350;
}

// ============== Effect: Blink ==============
uint16_t mode_blink() {
  uint32_t cycleTime = (255 - SEGMENT.speed) * 20;
  uint32_t onTime = FRAMETIME + ((cycleTime * SEGMENT.intensity) >> 8);
  cycleTime += FRAMETIME * 2;

  uint32_t it = strip.now / cycleTime;
  uint32_t rem = strip.now % cycleTime;

  bool on = (it != SEGENV.step || rem <= onTime);
  SEGENV.step = it;

  SEGMENT.fill(on ? SEGCOLOR(0) : SEGCOLOR(1));
  return FRAMETIME;
}

// ============== Effect: Strobe ==============
uint16_t mode_strobe() {
  uint32_t cycleTime = (255 - SEGMENT.speed) * 20;
  uint32_t onTime = FRAMETIME;
  cycleTime += FRAMETIME * 2;

  bool on = (strip.now % cycleTime) <= onTime;
  SEGMENT.fill(on ? SEGCOLOR(0) : SEGCOLOR(1));
  return FRAMETIME;
}

// ============== Effect: Breath ==============
uint16_t mode_breath() {
  uint32_t counter = (strip.now * ((SEGMENT.speed >> 3) + 10)) & 0xFFFF;
  counter = (counter >> 2) + (counter >> 4);

  uint16_t var = 0;
  if (counter < 16384) {
    if (counter > 8192)
      counter = 8192 - (counter - 8192);
    var = sin16(counter) / 103;
  }

  uint8_t lum = 30 + var;
  for (int i = 0; i < SEGLEN; i++) {
    SEGMENT.setPixelColor(i,
                          Segment::color_blend(SEGCOLOR(1), SEGCOLOR(0), lum));
  }
  return FRAMETIME;
}

// ============== Effect: Fade ==============
uint16_t mode_fade() {
  uint32_t counter = (strip.now * ((SEGMENT.speed >> 3) + 10));
  uint8_t lum = triwave16(counter) >> 8;

  for (int i = 0; i < SEGLEN; i++) {
    SEGMENT.setPixelColor(i,
                          Segment::color_blend(SEGCOLOR(1), SEGCOLOR(0), lum));
  }
  return FRAMETIME;
}

// ============== Effect: Rainbow ==============
uint16_t mode_rainbow() {
  uint32_t counter = (strip.now * ((SEGMENT.speed >> 2) + 2)) & 0xFFFF;
  counter = counter >> 8;

  SEGMENT.fill(SEGMENT.color_wheel(counter));
  return FRAMETIME;
}

// ============== Effect: Rainbow Cycle ==============
uint16_t mode_rainbow_cycle() {
  uint32_t counter = (strip.now * ((SEGMENT.speed >> 2) + 2)) & 0xFFFF;
  counter = counter >> 8;

  for (int i = 0; i < SEGLEN; i++) {
    uint8_t index = (i * (16 << (SEGMENT.intensity / 29)) / SEGLEN) + counter;
    SEGMENT.setPixelColor(i, SEGMENT.color_wheel(index));
  }
  return FRAMETIME;
}

// ============== Effect: Scan (Knight Rider) ==============
uint16_t mode_scan() {
  if (SEGLEN == 1)
    return mode_static();

  uint32_t cycleTime = 750 + (255 - SEGMENT.speed) * 150;
  uint32_t perc = strip.now % cycleTime;
  int prog = (perc * 65535) / cycleTime;
  int size = 1 + ((SEGMENT.intensity * SEGLEN) >> 9);
  int ledIndex = (prog * ((SEGLEN * 2) - size * 2)) >> 16;

  SEGMENT.fill(SEGCOLOR(1));

  int led_offset = ledIndex - (SEGLEN - size);
  led_offset = abs(led_offset);

  for (int j = led_offset; j < led_offset + size; j++) {
    SEGMENT.setPixelColor(j, SEGCOLOR(0));
  }
  return FRAMETIME;
}

// ============== Effect: Larson Scanner ==============
uint16_t mode_larson_scanner() {
  SEGMENT.fadeToBlackBy(64);

  uint32_t cycleTime = 750 + (255 - SEGMENT.speed) * 150;
  int pos = beatsin16(30, 0, SEGLEN - 1);

  SEGMENT.setPixelColor(pos, SEGCOLOR(0));
  return FRAMETIME;
}

// ============== Effect: Theater Chase ==============
uint16_t mode_theater_chase() {
  uint32_t cycleTime = 50 + (255 - SEGMENT.speed);
  uint32_t it = strip.now / cycleTime;

  int width = 3 + (SEGMENT.intensity >> 4);

  for (int i = 0; i < SEGLEN; i++) {
    if ((i + SEGENV.aux0) % width == 0) {
      SEGMENT.setPixelColor(i, SEGCOLOR(0));
    } else {
      SEGMENT.setPixelColor(i, SEGCOLOR(1));
    }
  }

  if (it != SEGENV.step) {
    SEGENV.aux0 = (SEGENV.aux0 + 1) % width;
    SEGENV.step = it;
  }
  return FRAMETIME;
}

// ============== Effect: Chase Rainbow ==============
uint16_t mode_chase_rainbow() {
  uint32_t cycleTime = 50 + (255 - SEGMENT.speed);
  uint32_t it = strip.now / cycleTime;

  int width = 3 + (SEGMENT.intensity >> 4);

  for (int i = 0; i < SEGLEN; i++) {
    if ((i + SEGENV.aux0) % width == 0) {
      SEGMENT.setPixelColor(i, SEGMENT.color_wheel(SEGENV.aux1 + (i * 5)));
    } else {
      SEGMENT.setPixelColor(i, SEGCOLOR(1));
    }
  }

  if (it != SEGENV.step) {
    SEGENV.aux0 = (SEGENV.aux0 + 1) % width;
    SEGENV.aux1 += 3;
    SEGENV.step = it;
  }
  return FRAMETIME;
}

// ============== Effect: Running Lights ==============
uint16_t mode_running_lights() {
  uint8_t x_scale = SEGMENT.intensity >> 2;
  uint32_t counter = (strip.now * SEGMENT.speed) >> 9;

  for (int i = 0; i < SEGLEN; i++) {
    uint8_t s = sin8(i * x_scale - counter);
    SEGMENT.setPixelColor(i, Segment::color_blend(SEGCOLOR(1), SEGCOLOR(0), s));
  }
  return FRAMETIME;
}

// ============== Effect: Twinkle ==============
uint16_t mode_twinkle() {
  SEGMENT.fade_out(224);

  uint32_t cycleTime = 20 + (255 - SEGMENT.speed) * 5;
  uint32_t it = strip.now / cycleTime;

  if (it != SEGENV.step) {
    uint16_t maxOn = map(SEGMENT.intensity, 0, 255, 1, SEGLEN);
    if (SEGENV.aux0 >= maxOn) {
      SEGENV.aux0 = 0;
      SEGENV.aux1 = random16();
    }
    SEGENV.aux0++;
    SEGENV.step = it;
  }

  uint16_t PRNG16 = SEGENV.aux1;
  for (uint16_t i = 0; i < SEGENV.aux0; i++) {
    PRNG16 = (uint16_t)(PRNG16 * 2053) + 13849;
    uint32_t p = (uint32_t)SEGLEN * (uint32_t)PRNG16;
    uint16_t j = p >> 16;
    SEGMENT.setPixelColor(j, SEGCOLOR(0));
  }
  return FRAMETIME;
}

// ============== Effect: Sparkle ==============
uint16_t mode_sparkle() {
  for (int i = 0; i < SEGLEN; i++) {
    SEGMENT.setPixelColor(i, SEGCOLOR(1));
  }

  uint32_t cycleTime = 10 + (255 - SEGMENT.speed) * 2;
  uint32_t it = strip.now / cycleTime;

  if (it != SEGENV.step) {
    SEGENV.aux0 = random16(SEGLEN);
    SEGENV.step = it;
  }
  SEGMENT.setPixelColor(SEGENV.aux0, SEGCOLOR(0));
  return FRAMETIME;
}

// ============== Effect: Dissolve ==============
uint16_t mode_dissolve() {
  if (!SEGENV.allocateData(SEGLEN))
    return mode_static();
  uint8_t *pixels = SEGENV.data;

  if (SEGENV.call == 0) {
    for (int i = 0; i < SEGLEN; i++)
      pixels[i] = 0;
    SEGENV.aux0 = 1;
  }

  for (int j = 0; j <= SEGLEN / 15; j++) {
    if (random8() <= SEGMENT.intensity) {
      int i = random16(SEGLEN);
      if (SEGENV.aux0) {
        if (pixels[i] == 0)
          pixels[i] = 1;
      } else {
        if (pixels[i] == 1)
          pixels[i] = 0;
      }
    }
  }

  for (int i = 0; i < SEGLEN; i++) {
    SEGMENT.setPixelColor(i, pixels[i] ? SEGCOLOR(0) : SEGCOLOR(1));
  }

  if (SEGENV.step > (255 - SEGMENT.speed) + 15U) {
    SEGENV.aux0 = !SEGENV.aux0;
    SEGENV.step = 0;
  } else {
    SEGENV.step++;
  }
  return FRAMETIME;
}

// ============== Effect: Color Wipe ==============
uint16_t mode_color_wipe() {
  if (SEGLEN == 1)
    return mode_static();

  uint32_t cycleTime = 750 + (255 - SEGMENT.speed) * 150;
  uint32_t perc = strip.now % cycleTime;
  uint16_t prog = (perc * 65535) / cycleTime;
  bool back = (prog > 32767);
  if (back)
    prog -= 32767;

  uint16_t ledIndex = (prog * SEGLEN) >> 15;

  for (uint16_t i = 0; i < SEGLEN; i++) {
    if (i < ledIndex) {
      SEGMENT.setPixelColor(i, back ? SEGCOLOR(1) : SEGCOLOR(0));
    } else {
      SEGMENT.setPixelColor(i, back ? SEGCOLOR(0) : SEGCOLOR(1));
    }
  }
  return FRAMETIME;
}

// ============== Effect: Fire 2012 ==============
uint16_t mode_fire_2012() {
  if (!SEGENV.allocateData(SEGLEN))
    return mode_static();
  byte *heat = SEGENV.data;

  uint8_t cooling = 55;
  uint8_t sparking = 120;

  // Cool down
  for (int i = 0; i < SEGLEN; i++) {
    heat[i] = qsub8(heat[i], random8(0, ((cooling * 10) / SEGLEN) + 2));
  }

  // Heat drift up
  for (int k = SEGLEN - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }

  // Random spark
  if (random8() < sparking) {
    int y = random8(7);
    if (y < SEGLEN)
      heat[y] = qadd8(heat[y], random8(160, 255));
  }

  // Map heat to colors
  for (int j = 0; j < SEGLEN; j++) {
    CRGB color = HeatColor(heat[j]);
    SEGMENT.setPixelColor(j, RGBW32(color.r, color.g, color.b, 0));
  }
  return FRAMETIME;
}

// ============== Effect: Meteor ==============
uint16_t mode_meteor() {
  SEGMENT.fadeToBlackBy(64);

  uint32_t cycleTime = 30 + (255 - SEGMENT.speed) * 2;
  if (strip.now - SEGENV.aux0 > cycleTime) {
    SEGENV.aux0 = strip.now;
    SEGENV.step++;
    if (SEGENV.step >= SEGLEN * 2)
      SEGENV.step = 0;
  }

  uint16_t pos = SEGENV.step % (SEGLEN * 2);
  if (pos < SEGLEN) {
    SEGMENT.setPixelColor(pos, SEGCOLOR(0));
  }
  return FRAMETIME;
}

// ============== Effect: Meteor Smooth ==============
uint16_t mode_meteor_smooth() {
  SEGMENT.fadeToBlackBy(SEGMENT.intensity >> 2);

  uint16_t pos = beatsin16(SEGMENT.speed / 8, 0, SEGLEN - 1);
  SEGMENT.setPixelColor(pos, SEGCOLOR(0));

  return FRAMETIME;
}

// ============== Effect: Comet ==============
uint16_t mode_comet() {
  SEGMENT.fadeToBlackBy(SEGMENT.intensity >> 2);

  uint16_t pos = beatsin16(SEGMENT.speed / 4, 0, SEGLEN - 1);
  SEGMENT.setPixelColor(pos, SEGMENT.color_wheel(SEGENV.aux1++));

  return FRAMETIME;
}

// ============== Effect: Juggle ==============
uint16_t mode_juggle() {
  SEGMENT.fadeToBlackBy(20);

  byte dothue = 0;
  for (int i = 0; i < 8; i++) {
    uint16_t pos = beatsin16(i + 7, 0, SEGLEN - 1);
    SEGMENT.setPixelColor(pos, SEGMENT.color_wheel(dothue));
    dothue += 32;
  }
  return FRAMETIME;
}

// ============== Effect: Palette ==============
uint16_t mode_palette() {
  for (int i = 0; i < SEGLEN; i++) {
    uint8_t colorIndex = (i * 255 / SEGLEN) + (strip.now / 50);
    SEGMENT.setPixelColor(i, SEGMENT.color_from_palette(i, true, true, 0));
  }
  return FRAMETIME;
}

// ============== Effect: Colorwaves ==============
uint16_t mode_colorwaves() {
  uint16_t t = strip.now >> 2;

  for (int i = 0; i < SEGLEN; i++) {
    uint8_t index = sin8(i * 16 + t);
    CRGB color = ColorFromPalette(Segment::getCurrentPalette(), index, 255);
    SEGMENT.setPixelColor(i, RGBW32(color.r, color.g, color.b, 0));
  }
  return FRAMETIME;
}

// ============== Effect: BPM ==============
uint16_t mode_bpm() {
  uint8_t beat = beatsin8(SEGMENT.speed / 4, 64, 255);

  for (int i = 0; i < SEGLEN; i++) {
    uint8_t colorIndex = (i * 256 / SEGLEN) + beat;
    CRGB color =
        ColorFromPalette(Segment::getCurrentPalette(), colorIndex, beat);
    SEGMENT.setPixelColor(i, RGBW32(color.r, color.g, color.b, 0));
  }
  return FRAMETIME;
}

// ============== Effect: Glitter ==============
uint16_t mode_glitter() {
  // Background
  for (int i = 0; i < SEGLEN; i++) {
    SEGMENT.setPixelColor(i, SEGCOLOR(1));
  }

  // Add glitter
  if (random8() < SEGMENT.intensity) {
    int pos = random16(SEGLEN);
    SEGMENT.setPixelColor(pos, SEGCOLOR(0));
  }

  // Fade existing
  SEGMENT.fade_out(255 - SEGMENT.speed);

  return FRAMETIME;
}

// ============== Effect: Sinelon ==============
uint16_t mode_sinelon() {
  SEGMENT.fadeToBlackBy(20);

  int pos = beatsin16(SEGMENT.speed / 8, 0, SEGLEN - 1);
  SEGMENT.setPixelColor(pos, SEGMENT.color_wheel(SEGENV.aux0));
  SEGENV.aux0 += 3;

  return FRAMETIME;
}

// ============== Effect: Police ==============
uint16_t mode_police() {
  uint32_t cycleTime = 100 + (255 - SEGMENT.speed) * 2;
  uint32_t it = strip.now / cycleTime;

  int half = SEGLEN / 2;

  if ((it / 3) % 2 == 0) {
    // Red side
    for (int i = 0; i < half; i++)
      SEGMENT.setPixelColor(i, 0xFF0000);
    for (int i = half; i < SEGLEN; i++)
      SEGMENT.setPixelColor(i, 0x000000);
  } else {
    // Blue side
    for (int i = 0; i < half; i++)
      SEGMENT.setPixelColor(i, 0x000000);
    for (int i = half; i < SEGLEN; i++)
      SEGMENT.setPixelColor(i, 0x0000FF);
  }

  SEGENV.step = it;
  return FRAMETIME;
}

// ============== Effect Runner ==============
uint16_t runEffect(uint8_t mode) {
  strip.updateNow();
  SEGENV.call++;

  switch (mode) {
  case FX_MODE_STATIC:
    return mode_static();
  case FX_MODE_BLINK:
    return mode_blink();
  case FX_MODE_BREATH:
    return mode_breath();
  case FX_MODE_COLOR_WIPE:
    return mode_color_wipe();
  case FX_MODE_RAINBOW:
    return mode_rainbow();
  case FX_MODE_RAINBOW_CYCLE:
    return mode_rainbow_cycle();
  case FX_MODE_SCAN:
    return mode_scan();
  case FX_MODE_FADE:
    return mode_fade();
  case FX_MODE_THEATER_CHASE:
    return mode_theater_chase();
  case FX_MODE_RUNNING_LIGHTS:
    return mode_running_lights();
  case FX_MODE_TWINKLE:
    return mode_twinkle();
  case FX_MODE_SPARKLE:
    return mode_sparkle();
  case FX_MODE_STROBE:
    return mode_strobe();
  case FX_MODE_CHASE_RAINBOW:
    return mode_chase_rainbow();
  case FX_MODE_LARSON_SCANNER:
    return mode_larson_scanner();
  case FX_MODE_COMET:
    return mode_comet();
  case FX_MODE_FIRE_2012:
    return mode_fire_2012();
  case FX_MODE_METEOR:
    return mode_meteor();
  case FX_MODE_METEOR_SMOOTH:
    return mode_meteor_smooth();
  case FX_MODE_JUGGLE:
    return mode_juggle();
  case FX_MODE_PALETTE:
    return mode_palette();
  case FX_MODE_COLORWAVES:
    return mode_colorwaves();
  case FX_MODE_BPM:
    return mode_bpm();
  case FX_MODE_GLITTER:
    return mode_glitter();
  case FX_MODE_SINELON:
    return mode_sinelon();
  case FX_MODE_DISSOLVE:
    return mode_dissolve();
  // Add more cases as needed
  default:
    return mode_static();
  }
}

// ============== Service Function ==============
void WS2812FX_Simple::service() {
  now = millis();
  for (uint8_t i = 0; i < numSegments; i++) {
    if (segments[i].on && now >= segments[i].next_time) {
      setCurrentSegment(i);
      uint16_t delay = runEffect(segments[i].mode);
      segments[i].next_time = now + delay;
    }
  }
}
