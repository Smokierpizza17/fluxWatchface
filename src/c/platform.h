// Per-platform constants. The layout table (flux_layout.c) is authored for the Pebble Round 2 glyph area
// (154x190 at 53,35 on 260x260); on other screens the tile rectangles are remapped onto that platform's
// glyph area at run time (flux_shape_for), so only the numbers below differ.
#pragma once
#define FLUX_TAB_X 53            // glyph area the table was generated for
#define FLUX_TAB_Y 35
#define FLUX_TAB_W 154
#define FLUX_TAB_H 190

#if defined(PBL_PLATFORM_EMERY) || defined(FLUX_HOST_EMERY)   // Pebble Time 2: 200x228, rectangular
#define FLUX_PLAT_EMERY 1
#define FLUX_W       200
#define FLUX_H       228
#define FLUX_SW      18      // stroke width, even so edges land on pixel boundaries
#define FLUX_RC      14      // corner radius of the centre line
#define FLUX_TICK    11      // centre-line length of the little end ticks (2, 3, 5, 6, 9)
#define FLUX_AREA_X  14      // where the glyph area sits on this screen (same aspect as the original cell)
#define FLUX_AREA_Y  8
#define FLUX_AREA_W  172
#define FLUX_AREA_H  212
#else                                                          // Pebble Round 2: 260x260, round
#define FLUX_PLAT_GABBRO 1
#define FLUX_W       260
#define FLUX_H       260
#define FLUX_SW      16
#define FLUX_RC      13
#define FLUX_TICK    10
#define FLUX_AREA_X  FLUX_TAB_X
#define FLUX_AREA_Y  FLUX_TAB_Y
#define FLUX_AREA_W  FLUX_TAB_W
#define FLUX_AREA_H  FLUX_TAB_H
#endif
#define FLUX_CX      (FLUX_W / 2)
#define FLUX_CY      (FLUX_H / 2)
#define FLUX_HS      (FLUX_SW / 2)
