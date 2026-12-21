// ---------------------------------------------------------------------------
// Flux for Pebble Round 2 - animation / look settings.
// Everything here is a compile-time default that seeds the runtime FluxCfg
// (see flux_cfg_default() in flux_anim.c), so a Clay / AppMessage settings page
// can later overwrite the same struct without touching the animation code.
// ---------------------------------------------------------------------------
#pragma once

// Transition between two minutes
#define FLUX_TR_NONE   0   // jump
#define FLUX_TR_MOOOK  1   // Pebble "moook" frame table (embedded-gui animation_timing.rs)
#define FLUX_TR_CUBIC  2   // plain ease-in-out cubic
#define FLUX_TRANSITION        FLUX_TR_MOOOK

// moook: [in-table: 3 frames][N linear mid frames][out-table: 4 frames]
#define FLUX_MOOK_MID_FRAMES   1              // N (0 = pure interpolate_moook)
#define FLUX_MOOK_IN           { 0, 1, 20 }   // px travelled in the first 3 frames (capped, see below)
#define FLUX_MOOK_OUT          { 4, 2, 1, 0 } // px of overshoot past the target in the last 4 frames
#define FLUX_MOOK_CAP_PCT      40             // in/overshoot offsets are limited to this % of the travel
#define FLUX_FRAME_MS          33             // one animation frame (~30 fps)

// cubic
#define FLUX_CUBIC_MS          380

// shared
#define FLUX_SLOWMO_PCT        100            // 100 = real time, 400 = 4x slower (handy in the emulator)
#define FLUX_SNAP_PIXELS       1              // round every point to whole pixels while moving
#define FLUX_FADE_X10          14             // moook: appearing/vanishing digits fade at this rate (x10)
#define FLUX_FADE_THRESHOLD    50             // a digit is drawn while its "alpha" >= this % (no real alpha on e-paper)

// Colours used when the settings page is on "Custom" and nothing has been chosen yet (any GColor)
#define FLUX_INK               GColorWhite   // colour set A
#define FLUX_BG                GColorBlack
#define FLUX_INK_B             GColorBlack   // colour set B (only used with seconds on)
#define FLUX_BG_B              GColorWhite

// Debug: time runs this many times faster than real (1 = normal). The seconds wipe follows it as well,
// e.g. 60 = one displayed minute per real second. Anything but 1 uses a timer instead of the tick service.
#define FLUX_TIME_SPEED        1
#define FLUX_CLOCK_POLL_MS     50             // poll interval when FLUX_TIME_SPEED != 1
// Debug: stretch every glyph transition by this factor (1 = normal speed).
#define FLUX_ANIM_SLOWDOWN     8

// Colour scheme "changes every hour": {A, B} backgrounds as 0xRRGGBB, indexed by hour % 6.
// With seconds on, the wipe alternates every minute: even minutes A -> B, odd minutes B -> A.
// The last wipe of an hour (xx:59) ends on the NEXT hour's A. Snapped to the nearest of the 64 e-paper colours.
#define FLUX_HOUR_PALETTE { \
  {0x00E58A,0x5577FF}, {0xFF7A45,0xFF35B5}, {0xFF35B5,0x00BCD4}, \
  {0x00BCD4,0xFF3B6A}, {0xFF3B6A,0xFFF02B}, {0xA855FF,0xFF7A45} }
#define FLUX_DIGIT_A      0x000000   // digits over colour A
#define FLUX_DIGIT_B      0xD9D9D9   // digits over colour B
