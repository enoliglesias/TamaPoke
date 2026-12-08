#include "fx.h"

#if HAS_PARTICLES
#include <Arduino.h>
#include "Arduino_GFX_Library.h"
#include "sky.h"

extern Arduino_Canvas *gfx;

enum PartKind : uint8_t { PK_SPARK, PK_HEART, PK_CHIP, PK_MOTE, PK_Z };

struct Particle {
  bool live = false;
  PartKind kind = PK_SPARK;
  uint16_t color = 0;
  uint8_t size = 0;       // pixels at birth
  uint32_t born = 0;      // may be in the future: scheduled, not drawn yet
  uint16_t life = 0;      // ms
  float x = 0, y = 0;     // canvas pixels
  float vx = 0, vy = 0;   // px/s
  float ay = 0;           // px/s^2 (gravity for chips, a gentle lift for hearts)
  float drag = 0;         // fraction of the speed lost per second
  float tx = 0, ty = 0;   // motes: where they are drawn in to
  float phase = 0;        // sway and twinkle offset
};

static const int kMax = 96;
static Particle parts_[kMax];
static uint32_t lastMs_ = 0;

static const uint16_t kWhite = 0xFFFF;
static const uint16_t kGold = 0xFF0E;      // (255, 224, 112)
static const uint16_t kPink = 0xFAD1;      // (255, 90, 140)
static const uint16_t kShell = 0xFFBA;     // (255, 244, 214), the egg's cream
static const uint16_t kShellSpot = 0x7E2E; // (124, 197, 118), its spots

static float frand(float lo, float hi) { return lo + (hi - lo) * (float)random(10001) / 10000.0f; }

static Particle *spawn(PartKind kind, float x, float y, uint32_t born, uint16_t life) {
  for (Particle &p : parts_) {
    if (p.live) continue;
    p = Particle();
    p.live = true;
    p.kind = kind;
    p.x = x;
    p.y = y;
    p.born = born;
    p.life = life;
    p.phase = frand(0, 6.28f);
    return &p;
  }
  return nullptr;  // pool full: a burst simply comes out a little thinner
}

static void sparkBurst(float x, float y, uint32_t now, int n, float vmin, float vmax, uint16_t life) {
  for (int i = 0; i < n; i++) {
    Particle *p = spawn(PK_SPARK, x, y, now + random(80), life + random(life / 2));
    if (!p) return;
    float a = frand(0, 6.28f), v = frand(vmin, vmax);
    p->vx = cosf(a) * v;
    p->vy = sinf(a) * v;
    p->drag = 2.2f;
    p->ay = 40;
    p->size = 4 + random(4);
    p->color = (i % 3) ? kGold : kWhite;
  }
}

static void chips(float x, float y, uint32_t now, int n, float vmin, float vmax) {
  for (int i = 0; i < n; i++) {
    Particle *p = spawn(PK_CHIP, x + frand(-20, 20), y + frand(-20, 20), now + random(40), 900 + random(500));
    if (!p) return;
    float a = frand(-2.9f, -0.25f), v = frand(vmin, vmax);  // upwards and outwards
    p->vx = cosf(a) * v;
    p->vy = sinf(a) * v;
    p->ay = 900;
    p->size = 6 + random(6);
    p->color = (i % 4 == 0) ? kShellSpot : kShell;
  }
}

void fxBurst(FxBurst kind, int16_t x, int16_t y, uint32_t now) {
  switch (kind) {
    case FX_HEART: {
      Particle *p = spawn(PK_HEART, x + frand(-24, 24), y, now, 1500 + random(400));
      if (!p) return;
      p->vy = frand(-75, -55);
      p->vx = frand(-12, 12);
      p->size = 2 + random(2);  // pixel scale of the 7x6 heart
      p->color = kPink;
      break;
    }
    case FX_EGG_CRACK:
      chips(x, y, now, 6, 140, 300);
      break;
    case FX_HATCH:
      chips(x, y, now, 22, 220, 520);
      sparkBurst(x, y, now + 60, 18, 120, 360, 700);
      break;
    case FX_EVOLVE_GATHER:
      for (int i = 0; i < 2; i++) {
        float a = frand(0, 6.28f), r = frand(170, 230);
        Particle *p = spawn(PK_MOTE, x + cosf(a) * r, y + sinf(a) * r, now + random(60), 650 + random(350));
        if (!p) return;
        p->tx = x;
        p->ty = y;
        p->vx = p->x;  // motes keep their start point here and move on a curve
        p->vy = p->y;
        p->size = 3 + random(3);
        p->color = random(2) ? kWhite : kGold;
      }
      break;
    case FX_EVOLVE_BURST:
      sparkBurst(x, y, now, 40, 160, 460, 1100);
      break;
    case FX_WAKE:
      sparkBurst(x, y, now, 14, 90, 220, 800);
      break;
    case FX_SLEEP_Z: {
      Particle *p = spawn(PK_Z, x, y, now, 2600);
      if (!p) return;
      p->vy = -24;
      p->vx = 9;
      p->color = 0xCEBE;  // (200, 212, 240)
      break;
    }
  }
}

// --- Drawing ---------------------------------------------------------------------

static const uint8_t kHeart[6] = {0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08};  // 7 wide, MSB at the left

static void pixelHeart(int cx, int cy, int scale, uint16_t color) {
  for (int r = 0; r < 6; r++)
    for (int c = 0; c < 7; c++)
      if (kHeart[r] & (0x40 >> c)) gfx->fillRect(cx + (c - 3) * scale, cy + (r - 3) * scale, scale, scale, color);
  gfx->fillRect(cx - 2 * scale, cy - 2 * scale, scale, scale, kWhite);  // the shine
}

static const uint8_t kZ[5] = {0x1F, 0x02, 0x04, 0x08, 0x1F};  // 5 wide, MSB at the left

static void pixelZ(int cx, int cy, int scale, uint16_t color) {
  for (int r = 0; r < 5; r++)
    for (int c = 0; c < 5; c++)
      if (kZ[r] & (0x10 >> c)) gfx->fillRect(cx + (c - 2) * scale, cy + (r - 2) * scale, scale, scale, color);
}

static void star(int x, int y, int arm, uint16_t color) {
  gfx->fillRect(x - 1, y - 1, 3, 3, color);
  gfx->drawFastHLine(x - arm, y, arm * 2 + 1, color);
  gfx->drawFastVLine(x, y - arm, arm * 2 + 1, color);
}

// Sparkles are four-point stars that twinkle, shell chips spinning shards
static void drawOne(const Particle &p, float age /* 0..1 */, uint32_t now) {
  const int x = (int)p.x, y = (int)p.y;
  switch (p.kind) {
    case PK_SPARK:
    case PK_MOTE: {
      float s = p.size * (p.kind == PK_MOTE ? 1.0f : 1.0f - age);
      float tw = 0.6f + 0.4f * sinf(now * 0.025f + p.phase);
      star(x, y, (int)(s * 1.4f * tw) + 1, p.color);
      break;
    }
    case PK_HEART:
      if (age < 0.9f) pixelHeart(x + (int)(10 * sinf(now * 0.006f + p.phase)), y, p.size + 1, p.color);  // sways
      break;
    case PK_Z: {  // grows as it rises, and fades into the sky behind it at the end
      uint16_t c = p.color;
#if HAS_SKY_DETAIL
      if (age > 0.6f) {
        const int k = (int)((age - 0.6f) / 0.4f * 8);
        const uint16_t bg = skyBackdrop(y);
        const int r = ((c >> 11) * (8 - k) + (bg >> 11) * k) / 8, g = (((c >> 5) & 63) * (8 - k) + ((bg >> 5) & 63) * k) / 8,
                  b = ((c & 31) * (8 - k) + (bg & 31) * k) / 8;
        c = (uint16_t)(r << 11 | g << 5 | b);
      }
#else
      if (age > 0.85f) break;
#endif
      pixelZ(x + (int)(6 * sinf(now * 0.004f + p.phase)), y, 2 + (int)(age * 2.5f), c);
      break;
    }
    case PK_CHIP: {
      if (age > 0.75f && ((now / 60) % 2)) break;  // blinks out at the end
      const float a = now * 0.012f + p.phase, s = p.size;
      gfx->fillTriangle(x + (int)(cosf(a) * s), y + (int)(sinf(a) * s),
                        x + (int)(cosf(a + 2.3f) * s * 0.7f), y + (int)(sinf(a + 2.3f) * s * 0.7f),
                        x + (int)(cosf(a + 4.0f) * s * 0.8f), y + (int)(sinf(a + 4.0f) * s * 0.8f), p.color);
      break;
    }
  }
}

void fxDraw(uint32_t now, int16_t groundY) {
  float dt = lastMs_ ? (now - lastMs_) / 1000.0f : 0.0f;
  if (dt > 0.1f) dt = 0.1f;  // after a pause, no long jumps
  lastMs_ = now;
  for (Particle &p : parts_) {
    if (!p.live) continue;
    if ((int32_t)(now - p.born) < 0) continue;  // scheduled for later
    uint32_t t = now - p.born;
    if (t >= p.life) {
      p.live = false;
      continue;
    }
    const float age = (float)t / p.life;
    if (p.kind == PK_MOTE) {
      float e = age * age * (3 - 2 * age);  // ease in and out towards the target
      float curl = sinf(age * 3.14f) * 40;   // and a little curl on the way
      p.x = p.vx + (p.tx - p.vx) * e + curl * (p.ty - p.vy) / 200;
      p.y = p.vy + (p.ty - p.vy) * e - curl * (p.tx - p.vx) / 200;
    } else {
      p.vy += p.ay * dt;
      float k = 1.0f - p.drag * dt;
      if (k < 0) k = 0;
      p.vx *= k;
      p.vy *= k;
      p.x += p.vx * dt;
      p.y += p.vy * dt;
      if (p.kind == PK_CHIP && p.y > groundY && p.vy > 0) {  // bounce, losing most of it
        p.y = groundY;
        p.vy *= -0.35f;
        p.vx *= 0.6f;
      }
    }
    drawOne(p, age, now);
  }
}

#endif
