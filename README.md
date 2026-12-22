# Flux for Pebble

A recreation of the Apple Watch **Flux** watch face for Pebble. Four huge digits fill the screen, and every digit is a vector stroke that morphs into the next one using Pebble's *moook* animation timing. With seconds enabled, a colour wipe rises from the bottom of the screen once per minute.

| Pebble Round 2 (`gabbro`, 260×260, round) | Pebble Time 2 (`emery`, 200×228) |
|:---:|:---:|
| ![Round 2](docs/flux-round2.gif) | ![Time 2](docs/flux-time2.gif) |

*Both clips are rendered on a PC with the watch's own C code, played at 10× speed (17:58:50 → 18:00:30). The 17:59 wipe ends on the 18:00 hour colour.*

## Features

- **1,440 hand-extracted digit layouts**, one per minute of the day, so the digits change size and position exactly like the original face.
- **Pixel-exact strokes.** Digits are drawn by a small custom rasteriser straight into the frame buffer with no anti-aliasing. Edges land on whole pixels, which suits the 64-colour e-paper display.
- **Morphing digits** using Pebble's moook timing, or a plain cubic ease. Every glyph has the same number of centre-line points, so any digit can turn into any other.
- **Seconds wipe** (optional). A coloured boundary climbs from the bottom to the top over one minute. The colours alternate between two sets, **A** and **B**, so each minute starts on the colour the last one ended on, with no jump at the minute change.
- **Colour schemes:** *changes every hour* (an eight-pair palette, indexed by `hour % 8`) or *custom* (pick A and B yourself).
- **12h / 24h**: follows the watch's own time format setting. 12-hour style shows 1–12 with no AM/PM; the by-hour colours still follow the 24-hour clock.
- **Settings page** (Clay) in the Pebble app.
- **Timeline Quick View** handling: the time shifts up when the peek appears. (Quick View is not supported on round watches, so this only matters on Time 2.)

### How the colours work

With seconds on, even minutes wipe **A → B** (B rises from the bottom) and odd minutes wipe **B → A**. In the by-hour scheme the wipe at `xx:59` ends on the **next hour's** A, so at 15:59 the face starts on hour 15's B and finishes on hour 16's A. With a custom scheme, A and B simply alternate, ignoring hour changes. With seconds off, the face stays on A.

Digits are black (`#000000`) over A and white (`#FFFFFF`) over B in the by-hour scheme. A is always a bright colour and B a dark one, and every pair has a contrast ratio of at least 5:1. Colours are snapped to the display's 64-colour palette (each channel to 00/55/AA/FF).

## Building

**CloudPebble:** create a native project, import this repository (or upload a zip of it), tick *Gabbro* and/or *Emery* under *Settings → Targets*, and build. Settings → *Configurable* must be on, and the six message keys in `package.json` must be present.

**Pebble SDK:**

```sh
pebble build
pebble install --emulator gabbro      # or emery
```

## Settings

| Setting | |
|---|---|
| Colour scheme | *Changes every hour* or *Custom* |
| Show seconds (colour wipe) | *Always off*, *Always on* or *With backlight/tap*. The face redraws once per second while seconds show, so *Always on* uses the most battery. *With backlight/tap* shows seconds only while the backlight is on, or for `FLUX_SECONDS_TAP_MS` (5 s) after a wrist tap, and shows the plain A colours otherwise |
| Colour A: background / foreground | Custom scheme only |
| Colour B: background / foreground | Custom scheme with seconds not *Always off* |

## Tuning (`src/c/config.h`)

All values are compile-time defaults that seed a runtime `FluxCfg`.

- Transition type (none / moook / cubic), moook mid frames, in/out tables, overshoot cap, frame time, cubic duration.
- `FLUX_FADE_*`: how appearing and vanishing digits fade.
- `FLUX_HOUR_PALETTE`, `FLUX_DIGIT_A`, `FLUX_DIGIT_B`: the by-hour colours.
- **Debug:**
  - `FLUX_TIME_SPEED`: run the clock this many times faster than real, and the seconds wipe follows it. `60` is one minute per second. **Keep it at `1` for release.**
  - `FLUX_SLOWMO_PCT`: stretch every digit transition, e.g. `400` is 4× slower. **Keep it at `100` for release.**

## How it works

| | |
|---|---|
| Tile rectangles for all 1,440 times (digit, rectangle, shape parameter), already snapped and aligned to whole pixels | `src/c/flux_layout.c` (~48 KB of data), generated from `tools/slots.json` |
| Glyph centre lines (corner rounding, 128-point arc-length resample) | Built on the watch when the minute changes (8 glyphs). Precomputing them would cost ~1.4 MB. |
| Frame blend | Per frame, 4 glyphs × 128 points |
| Rasterisation | `flux_raster.c`: strokes go directly into the frame buffer using pixel-centre sampling, with collinear runs merged into single quads and mitre joins |
| Platforms | `platform.h`. The layout table is authored for the Round 2 glyph area, and other screens remap it at run time (within 1 px of a table generated for that screen) |

Source layout:

```
src/c/     flux_glyph.c   digit shapes and per-minute layout lookup
           flux_anim.c    moook / cubic timing, point blending
           flux_raster.c  stroke rasteriser
           flux_layout.c  generated layout table
           platform.h     per-platform constants
           main.c         window, clock, timers, settings, frame-buffer glue
src/pkjs/  Clay settings page
tools/     slots.json (source data for the layout table)
```

The layout generators (`gen_layout.py`, `gen_slots.py`) and the PC render / GIF harness used for the clips above are not included in this repository.

### Host build (no SDK needed)

The portable core (`flux_*.c`, everything except `main.c`) has no Pebble headers and compiles on a PC, which is a quick way to catch errors without the SDK:

```sh
gcc -std=c11 -Wall -Wextra -fsyntax-only src/c/flux_*.c                     # Round 2 geometry
gcc -std=c11 -Wall -Wextra -fsyntax-only -DFLUX_HOST_EMERY src/c/flux_*.c   # Time 2 geometry
```

## Status and caveats

- The C core is tested on a PC. The Pebble-specific glue in `main.c` builds in CloudPebble for `gabbro` and `emery`. Behaviour on real hardware has not been verified. Performance with seconds on is untested: the core does its geometry in `float`, which the Pebble SDK may compile to software floating point, and with seconds on the whole face is redrawn every second.
- **Open: measure and, if needed, speed up drawing on real hardware.** Needs a watch: the emulator's timings are not representative.
  1. Log how long `update_proc` takes (e.g. `time_ms()` before and after, via `APP_LOG`), with seconds on and off, on both Time 2 and Round 2.
  2. If the once-per-second redraw is too slow, cache the drawn digits as per-row spans once per minute (the shapes only change at the minute; between changes only the wipe line moves), so each second just fills spans instead of re-running the float rasteriser.
  3. Only if that is not enough, convert `flux_stroke` / `fill_poly` and then `flux_frame` to fixed-point. `flux_glyph` runs only at the minute change and can stay in `float`.
- On Time 2, Timeline Quick View shifts the time up by half the overlay height, but the glyph area (212 px) is taller than the free area, so the top can clip. Scaling the glyphs during the peek would fix this.
- The glyph shapes are a hand-tuned approximation of the original numerals, with the 4, 6, 7, 8, 2 and 5 adjusted to look right at this resolution.

## Credits

Apple Watch Flux face by Apple. This is an independent, unofficial recreation. *moook* timing is a port of `animation_timing.rs` from the `embedded-gui` crate.
