// Digit geometry. A direct port of raw()/glyph() from the web prototype.
// Each digit is a centre-line polyline; corners are rounded with quadratic Beziers and the
// result is resampled to FLUX_NP points by arc length so that every digit has the same point count.
#include "flux.h"
#include <math.h>
#include <string.h>

typedef struct { float u, v; uint8_t sharp; float rmul; } Vtx;

static float rnd(float x) { return floorf(x + 0.5f); }          // JS Math.round (half up)
static float fmx(float a, float b) { return a > b ? a : b; }
static float fmn(float a, float b) { return a < b ? a : b; }

#define PUSH(U, V)          do { o[n].u = (U); o[n].v = (V); o[n].sharp = 0; o[n].rmul = 1; n++; } while (0)
#define PUSHS(U, V)         do { o[n].u = (U); o[n].v = (V); o[n].sharp = 1; o[n].rmul = 1; n++; } while (0)
#define PUSHR(U, V, RM)     do { o[n].u = (U); o[n].v = (V); o[n].sharp = 0; o[n].rmul = (RM); n++; } while (0)

// unit-space centre line; W,H = centre-line box in px.
static int build_raw(int d, bool has_par, float par, float W, float H, Vtx *o) {
  const float SW = FLUX_SW, HS = FLUX_HS, TICK = FLUX_TICK;
  const float Hd = fmx(H, 1), Wd = fmx(W, 1), tk = TICK / Hd;
  int n = 0;
  switch (d) {
  case 0: PUSH(0, .5f); PUSH(0, 0); PUSH(1, 0); PUSH(1, 1); PUSH(0, 1); PUSH(0, .5f); break;
  case 1: {
    float f = has_par ? par : fmn(.3f, SW * 2.6f / Hd);
    float dx = W, dy = -f * H, l = hypotf(dx, dy); if (l == 0) l = 1;
    float e = 1.6f * HS;
    PUSH(-dx / l * e / Wd, f - dy / l * e / Hd); PUSHS(1, 0); PUSH(1, 1); break; }
  case 2:  // as in the original: small top-left tick, big rounded shoulder, shallow diagonal, short left stem, flat base
    PUSH(0, tk); PUSHR(0, 0, 1); PUSHR(1, 0, 2.2f); PUSHR(1, .27f, 2.6f); PUSHR(0, .66f, 2.0f); PUSHS(0, 1); PUSH(1, 1); break;
  case 3: {
    float t = fmx(0, fmn(TICK, .5f * H - SW - 3)) / Hd; bool T = t * H >= 2;
    if (T) PUSH(0, t);
    PUSH(0, 0); PUSH(1, 0); PUSH(1, .5f); PUSH(.22f, .5f); PUSH(1, .5f); PUSH(1, 1); PUSH(0, 1);
    if (T) PUSH(0, 1 - t);
    break; }
  case 4: {
    float b = (has_par && par != 0) ? par : .55f;
    PUSH(1, 1); PUSH(1, -HS / Hd); PUSH(1, b); PUSH(0, b); PUSH(0, 0); break; }
  case 5: {  // flat top bar, straight stem, sharp stem/bowl junction, big round bowl, tick at the bottom-left
    float t = fmx(0, fmn(TICK, .5f * H - SW - 3)) / Hd; bool T = t * H >= 2;
    const float bt = .46f;
    PUSH(1, 0); PUSHS(0, 0); PUSHS(0, bt); PUSHR(1, bt, 1.3f); PUSHR(1, 1, 1.3f); PUSH(0, 1);
    if (T) PUSH(0, 1 - t);
    break; }
  case 6: case 9: {
    float tp = TICK; if ((SW + tp + 3) / Hd > .75f) tp = fmx(0, .75f * H - SW - 3);
    float vb = fmx(.45f, (SW + tp + 3) / Hd), t = tp / Hd; bool T = tp >= 2;
    if (d == 6) {
      if (T) PUSH(1, t);
      PUSH(1, 0); PUSH(0, 0); PUSH(0, 1); PUSH(1, 1); PUSH(1, vb); PUSH(0, vb);
    } else {
      if (T) PUSH(0, 1 - t);
      PUSH(0, 1); PUSH(1, 1); PUSH(1, 0); PUSH(0, 0); PUSH(0, 1 - vb); PUSH(1, 1 - vb);
    }
    break; }
  case 7: {  // rectangular bar + parallelogram diagonal; the diagonal's right edge leaves the bar's bottom-right corner
    float ub = has_par ? par : .2f, Hb = H + HS, t = .3f;
    for (int i = 0; i < 10; i++) t = (Wd + HS - HS * sqrtf(1 + t * t) - ub * Wd) / Hd;
    float xv = rnd(ub * Wd + t * Hb);
    PUSH(0, 0); PUSHS(1 + HS / Wd, 0); PUSHS(xv / Wd, 0); PUSH((xv - t * Hb) / Wd, Hb / Hd); break; }
  case 8: {  // two stacked loops; the rounded corners where they meet hint at the waist
    const float w = .46f, q = 1.15f;
    PUSH(.5f, w); PUSHR(0, w, q); PUSH(0, 0); PUSH(1, 0); PUSHR(1, w, q); PUSHR(0, w, q);
    PUSH(0, 1); PUSH(1, 1); PUSHR(1, w, q); PUSH(.5f, w); break; }
  default: PUSH(0, 1 - tk); PUSH(0, 1); PUSH(1, 1); PUSH(1, 0); PUSH(0, 0); PUSH(0, .55f); PUSH(1, .55f); break;
  }
  return n;
}

#define MAXV  16
#define MAXO  (MAXV * 12 + 4)

void flux_glyph(int d, int rx0, int ry0, int rx1, int ry1, float par_milli, float *out) {
  const float SW = FLUX_SW, HS = FLUX_HS, RC = FLUX_RC;
  const float W = fmx(rx1 - rx0 - SW, 0), H = fmx(ry1 - ry0 - SW, 0), x0 = rx0 + HS, y0 = ry0 + HS;
  const float par = par_milli / 1000.0f;
  bool has_pr = false; float pr = 0;
  if (d == 4 && par != 0) { has_pr = true; pr = fmn(.95f, fmx(.05f, (par * (ry1 - ry0) - HS) / fmx(H, 1))); }
  if (d == 1 && par != 0) { has_pr = true; pr = fmn(.6f, fmx(0, (par * (ry1 - ry0) - HS) / fmx(H, 1))); }
  if (d == 7 && par != 0) { has_pr = true; pr = (par * (rx1 - rx0) - HS) / fmx(W, 1); }
  Vtx V[MAXV]; int n = build_raw(d, has_pr, pr, W, H, V);

  float P[MAXV][2];
  for (int i = 0; i < n; i++) { P[i][0] = rnd(x0 + V[i].u * W); P[i][1] = rnd(y0 + V[i].v * H); }
  { // lengthen both ends by half a stroke so the butt caps reach the glyph box
    float ax = P[0][0], ay = P[0][1], bx = P[1][0], by = P[1][1], l = hypotf(ax - bx, ay - by);
    if (l > 0) { P[0][0] = ax + (ax - bx) / l * HS; P[0][1] = ay + (ay - by) / l * HS; }
    float cx = P[n - 1][0], cy = P[n - 1][1], ex = P[n - 2][0], ey = P[n - 2][1], m = hypotf(cx - ex, cy - ey);
    if (m > 0) { P[n - 1][0] = cx + (cx - ex) / m * HS; P[n - 1][1] = cy + (cy - ey) / m * HS; }
    if (d != 1 && d != 7) { P[0][0] = rnd(P[0][0]); P[0][1] = rnd(P[0][1]); P[n - 1][0] = rnd(P[n - 1][0]); P[n - 1][1] = rnd(P[n - 1][1]); }
  }

  static float O[MAXO][2]; int m = 0; int pin[MAXV + 2], np = 0;
  O[m][0] = P[0][0]; O[m][1] = P[0][1]; m++; pin[np++] = 0;
  for (int i = 1; i < n - 1; i++) {
    float ax = P[i - 1][0] - P[i][0], ay = P[i - 1][1] - P[i][1], bx = P[i + 1][0] - P[i][0], by = P[i + 1][1] - P[i][1];
    float la = hypotf(ax, ay), lb = hypotf(bx, by);
    if (la < 1e-6f || lb < 1e-6f) { O[m][0] = P[i][0]; O[m][1] = P[i][1]; m++; continue; }
    float c = (ax * bx + ay * by) / (la * lb);
    float rad = V[i].sharp ? 0 : RC * V[i].rmul;
    if (fabsf(c) > .997f || rad <= 0) { O[m][0] = P[i][0]; O[m][1] = P[i][1]; pin[np++] = m; m++; continue; }
    rad = fmn(rad, fmn(la * .5f, lb * .5f));
    float sx = P[i][0] + ax / la * rad, sy = P[i][1] + ay / la * rad, ex = P[i][0] + bx / lb * rad, ey = P[i][1] + by / lb * rad;
    for (int k = 0; k <= 10; k++) {
      float t = k / 10.0f, q = 1 - t;
      O[m][0] = q * q * sx + 2 * q * t * P[i][0] + t * t * ex; O[m][1] = q * q * sy + 2 * q * t * P[i][1] + t * t * ey; m++;
    }
  }
  O[m][0] = P[n - 1][0]; O[m][1] = P[n - 1][1]; m++;

  static float cum[MAXO]; cum[0] = 0;
  for (int i = 1; i < m; i++) cum[i] = cum[i - 1] + hypotf(O[i][0] - O[i - 1][0], O[i][1] - O[i - 1][1]);
  float L = cum[m - 1]; if (L == 0) L = 1;
  static float T[FLUX_NP];                          // static like O/cum: keeps ~0.5 KB off the app stack
  for (int j = 0; j < FLUX_NP; j++) T[j] = (float)j / (FLUX_NP - 1) * L;
  for (int q = 0; q < np; q++) { float a = cum[pin[q]]; int j = (int)rnd(a / L * (FLUX_NP - 1)); if (j > 0 && j < FLUX_NP - 1) T[j] = a; }
  int s = 0;
  for (int j = 0; j < FLUX_NP; j++) {
    while (s < m - 2 && cum[s + 1] < T[j]) s++;
    float seg = cum[s + 1] - cum[s], t = seg > 1e-9f ? fmn(1, fmx(0, (T[j] - cum[s]) / seg)) : 0;
    out[2 * j]     = O[s][0] + (O[s + 1][0] - O[s][0]) * t;
    out[2 * j + 1] = O[s][1] + (O[s + 1][1] - O[s][1]) * t;
  }
}

// Table coordinates -> this screen's glyph area (identity on the Round 2). Rounded half up; stays within 1 px of
// a layout generated directly for the screen (tools/gen_slots.py emery), and equal edges stay equal.
static int map_x(int x) { return FLUX_AREA_X + (2 * (x - FLUX_TAB_X) * FLUX_AREA_W + FLUX_TAB_W) / (2 * FLUX_TAB_W); }
static int map_y(int y) { return FLUX_AREA_Y + (2 * (y - FLUX_TAB_Y) * FLUX_AREA_H + FLUX_TAB_H) / (2 * FLUX_TAB_H); }

void flux_shape_for(int hour, int minute, FluxShape out[4]) {
  int idx = hour * 60 + minute;
  bool used[4] = { false, false, false, false };
  for (int k = flux_start[idx]; k < flux_start[idx + 1]; k++) {
    const FluxTile *t = &flux_tiles[k]; int slot = t->ds >> 4, d = t->ds & 15;
    const int x0 = map_x(t->x0), y0 = map_y(t->y0), x1 = map_x(t->x1), y1 = map_y(t->y1);
    flux_glyph(d, x0, y0, x1, y1, t->par, out[slot].p);
    out[slot].r[0] = x0; out[slot].r[1] = y0; out[slot].r[2] = x1; out[slot].r[3] = y1; out[slot].a = 1; used[slot] = true;
  }
  for (int i = 0; i < 4; i++) if (!used[i]) {   // absent slot: a collapsed digit at the centre
    flux_glyph(0, FLUX_CX - FLUX_HS, FLUX_CY - FLUX_HS, FLUX_CX + FLUX_HS, FLUX_CY + FLUX_HS, 0, out[i].p);
    out[i].r[0] = FLUX_CX - FLUX_HS; out[i].r[1] = FLUX_CY - FLUX_HS; out[i].r[2] = FLUX_CX + FLUX_HS; out[i].r[3] = FLUX_CY + FLUX_HS; out[i].a = 0;
  }
}
