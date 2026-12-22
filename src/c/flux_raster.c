// Tiny scan converter: pixel (x,y) is lit when its centre (x+.5, y+.5) lies inside the shape.
// Straight edges on integer coordinates therefore come out exactly pixel-aligned.
#include "flux.h"
#include <math.h>
#include <string.h>

// Rows above `split` use the top colour, rows from `split` down use the bottom colour (the seconds wipe).
void flux_fill_bg(FluxSurface *s, uint8_t top, uint8_t bottom, int split) {
  for (int y = 0; y < s->height; y++) if (s->maxx[y] >= s->minx[y]) memset(s->row[y] + s->minx[y], y < split ? top : bottom, s->maxx[y] - s->minx[y] + 1);
}

static void fill_poly(FluxSurface *s, const float *px, const float *py, int n, int cx0, int cy0, int cx1, int cy1, uint8_t col, uint8_t col2, int split) {
  float ymin = py[0], ymax = py[0];
  for (int i = 1; i < n; i++) {
    if (py[i] < ymin) ymin = py[i];
    if (py[i] > ymax) ymax = py[i];
  }
  int ys = (int)ceilf(ymin - .5f), ye = (int)ceilf(ymax - .5f) - 1;
  if (ys < cy0) ys = cy0;
  if (ye > cy1 - 1) ye = cy1 - 1;
  for (int y = ys; y <= ye; y++) {
    const float yc = y + .5f; float xl = 1e9f, xr = -1e9f;
    for (int i = 0; i < n; i++) {
      int j = i + 1 == n ? 0 : i + 1; float ya = py[i], yb = py[j];
      if ((ya <= yc && yc < yb) || (yb <= yc && yc < ya)) {
        float x = px[i] + (yc - ya) * (px[j] - px[i]) / (yb - ya);
        if (x < xl) xl = x;
        if (x > xr) xr = x;
      }
    }
    if (xl > xr) continue;
    int xs = (int)ceilf(xl - .5f), xe = (int)ceilf(xr - .5f) - 1;
    if (xs < cx0) xs = cx0;
    if (xe > cx1 - 1) xe = cx1 - 1;
    if (xs < s->minx[y]) xs = s->minx[y];
    if (xe > s->maxx[y]) xe = s->maxx[y];
    if (xs <= xe) memset(s->row[y] + xs, y < split ? col : col2, xe - xs + 1);
  }
}

void flux_stroke(FluxSurface *s, const float *pts, int n, const float clip[4], uint8_t col, uint8_t col2, int split, int yoff) {
  const float HS = FLUX_HS;
  int cx0 = (int)rintf(clip[0]), cy0 = (int)rintf(clip[1]) + yoff, cx1 = (int)rintf(clip[2]), cy1 = (int)rintf(clip[3]) + yoff;
  if (cx0 < 0) cx0 = 0;
  if (cy0 < 0) cy0 = 0;
  if (cx1 > FLUX_W) cx1 = FLUX_W;
  if (cy1 > s->height) cy1 = s->height;
  if (cx0 >= cx1 || cy0 >= cy1) return;
  // 1. drop repeated points and merge collinear runs (long straight strokes become one quad)
  static float qx[FLUX_NP], qy[FLUX_NP], dx[FLUX_NP], dy[FLUX_NP]; int m = 0;   // static: ~2 KB, kept off the small app stack
  qx[0] = pts[0]; qy[0] = pts[1] + yoff; m = 1;
  for (int i = 1; i < n; i++) {
    float x = pts[2 * i], y = pts[2 * i + 1] + yoff;
    if (fabsf(x - qx[m - 1]) < 1e-4f && fabsf(y - qy[m - 1]) < 1e-4f) continue;
    if (m >= 2) {
      float ax = qx[m - 1] - qx[m - 2], ay = qy[m - 1] - qy[m - 2], bx = x - qx[m - 1], by = y - qy[m - 1];
      float la = hypotf(ax, ay), lb = hypotf(bx, by);
      if (fabsf(ax * by - ay * bx) < 1e-3f * la * lb && ax * bx + ay * by > 0) { qx[m - 1] = x; qy[m - 1] = y; continue; }
    }
    qx[m] = x; qy[m] = y; m++;
  }
  if (m < 2) return;
  for (int i = 0; i + 1 < m; i++) { float ex = qx[i + 1] - qx[i], ey = qy[i + 1] - qy[i], l = hypotf(ex, ey); dx[i] = ex / l; dy[i] = ey / l; }
  // 2. one quad per segment
  for (int i = 0; i + 1 < m; i++) {
    float nx = -dy[i] * HS, ny = dx[i] * HS;
    float X[4] = { qx[i] + nx, qx[i + 1] + nx, qx[i + 1] - nx, qx[i] - nx }, Y[4] = { qy[i] + ny, qy[i + 1] + ny, qy[i + 1] - ny, qy[i] - ny };
    fill_poly(s, X, Y, 4, cx0, cy0, cx1, cy1, col, col2, split);
  }
  // 3. mitre wedge on the outer side of every bend (bevel beyond the limit 3, like canvas)
  for (int i = 1; i + 1 < m; i++) {
    float cr = dx[i - 1] * dy[i] - dy[i - 1] * dx[i], c = dx[i - 1] * dx[i] + dy[i - 1] * dy[i];
    if (fabsf(cr) < 1e-4f) continue;
    float sg = cr > 0 ? -1.f : 1.f;
    float n0x = -dy[i - 1] * HS * sg, n0y = dx[i - 1] * HS * sg, n1x = -dy[i] * HS * sg, n1y = dx[i] * HS * sg;
    float X[4], Y[4]; int k = 0;
    X[k] = qx[i]; Y[k] = qy[i]; k++;
    X[k] = qx[i] + n0x; Y[k] = qy[i] + n0y; k++;
    if (c >= -7.f / 9.f) { float f = 1.f / (1.f + c); X[k] = qx[i] + (n0x + n1x) * f; Y[k] = qy[i] + (n0y + n1y) * f; k++; }
    X[k] = qx[i] + n1x; Y[k] = qy[i] + n1y; k++;
    fill_poly(s, X, Y, k, cx0, cy0, cx1, cy1, col, col2, split);
  }
}

void flux_draw(FluxSurface *s, const FluxShape sh[4], uint8_t ink, uint8_t ink2, int split, int thr, int yoff) {
  for (int i = 0; i < 4; i++) if (sh[i].a * 100.f >= thr && sh[i].a > .01f) flux_stroke(s, sh[i].p, FLUX_NP, sh[i].r, ink, ink2, split, yoff);
}
