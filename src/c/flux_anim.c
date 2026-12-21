// Transitions: port of the web prototype's moook() / cubic blend, applied per point.
#include "flux.h"
#include <math.h>

#define NMAX 65535

void flux_cfg_default(FluxCfg *c) {
  static const int8_t in_[3] = FLUX_MOOK_IN, out_[4] = FLUX_MOOK_OUT;
  c->transition = FLUX_TRANSITION; c->mid_frames = FLUX_MOOK_MID_FRAMES; c->frame_ms = FLUX_FRAME_MS;
  c->cap_pct = FLUX_MOOK_CAP_PCT; c->cubic_ms = FLUX_CUBIC_MS; c->slowmo_pct = FLUX_SLOWMO_PCT;
  c->fade_x10 = FLUX_FADE_X10; c->fade_threshold_pct = FLUX_FADE_THRESHOLD; c->snap_pixels = FLUX_SNAP_PIXELS;
  for (int i = 0; i < 3; i++) c->in_tbl[i] = in_[i];
  for (int i = 0; i < 4; i++) c->out_tbl[i] = out_[i];
}

static float rnd(float x) { return floorf(x + 0.5f); }
static int32_t fdiv(int32_t a, int32_t b) { int32_t q = a / b; return ((a % b != 0) && ((a < 0) != (b < 0))) ? q - 1 : q; }

float flux_moook(int32_t norm, float from, float to, int mid, const FluxCfg *c) {
  if (from == to) return from;
  const float dir = from < to ? 1.f : -1.f, cap = fabsf(to - from) * c->cap_pct / 100.f;
  const int nIn = 3, nOut = 4, total = nIn + mid + nOut;
  int32_t fi = fdiv(norm * total + NMAX / (2 * total), NMAX);
  if (fi < 0) fi = 0;
  if (fi > total - 1) fi = total - 1;
  if (norm >= NMAX) return to;
  if (fi < nIn) return from + dir * fminf((float)c->in_tbl[fi], cap);
  if (fi < nIn + mid) {
    int32_t shifted = norm - nIn * NMAX / total, mn = fdiv(total * shifted, mid);
    float a = from + dir * fminf((float)c->in_tbl[nIn - 1], cap), b = to + dir * fminf((float)c->out_tbl[0], cap);
    return a + (float)mn * (b - a) / NMAX;
  }
  return to + dir * fminf((float)c->out_tbl[fi - nIn - mid], cap);
}

static float cubic(float t) { if (t < .5f) return 4 * t * t * t; float q = -2 * t + 2; return 1 - q * q * q / 2; }

uint32_t flux_duration_ms(const FluxCfg *c) {
  uint32_t base = c->transition == FLUX_TR_MOOOK ? (uint32_t)(3 + c->mid_frames + 4) * c->frame_ms
                : c->transition == FLUX_TR_CUBIC ? c->cubic_ms : 0;
  return base * c->slowmo_pct / 100;
}

bool flux_frame(const FluxShape from[4], const FluxShape to[4], uint32_t elapsed, const FluxCfg *c, FluxShape cur[4]) {
  const bool moo = c->transition == FLUX_TR_MOOOK;
  const uint32_t dur = flux_duration_ms(c);
  const float u = dur ? fminf(1.f, (float)elapsed / (float)dur) : 1.f;
  if (u >= 1.f) { for (int i = 0; i < 4; i++) cur[i] = to[i]; return false; }
  const int32_t norm = (int32_t)rnd(u * NMAX);
  const float e = cubic(u), fade = moo ? fminf(1.f, u * c->fade_x10 / 10.f) : e;
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < FLUX_NP * 2; k++) {
      float v = moo ? flux_moook(norm, from[i].p[k], to[i].p[k], c->mid_frames, c) : from[i].p[k] + (to[i].p[k] - from[i].p[k]) * e;
      cur[i].p[k] = c->snap_pixels ? rnd(v) : v;
    }
    for (int j = 0; j < 4; j++) {
      float v = moo ? flux_moook(norm, from[i].r[j], to[i].r[j], c->mid_frames, c) : from[i].r[j] + (to[i].r[j] - from[i].r[j]) * e;
      cur[i].r[j] = c->snap_pixels ? rnd(v) : v;
    }
    cur[i].a = from[i].a + (to[i].a - from[i].a) * fade;
  }
  return true;
}
