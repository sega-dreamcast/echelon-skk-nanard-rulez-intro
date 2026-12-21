# SKK / Nanard RuleZ! Dreamcast Intro

A small Sega Dreamcast intro written in 2001 by **nanard** / **Volk0r** of the
console cracking group **Echelon**, completed in 2026.

The original sources come from the `myintros` folder of the
[DreamCastIntros](https://github.com/miniupnp/DreamCastIntros) repository.
They served as a personal testbed and were never released: a starfield with an
ASCII logo, a bump-mapping effect whose height map (`TEXTURE.RAW`) was uploaded
separately and has since been lost, a still screen featuring mathematical test
curves, a commented-out plasma effect, and an unfinished snow routine
(`neige.s`) that never assembled.

This is a bare-metal program: no KallistiOS, no libc, linked directly at
`0x8c010000`.

## Overview

Each loop plays the following sequence in order:

| Part | Duration | Source |
|---|---|---|
| Starfield and the ASCII "Fighting The Stressos Forever" logo | 10 s | nanard |
| Bump mapping with a moving light source | 9 s | nanard (height map cycles every loop) |
| Water ripple distortion of the last bump frame ("Nanard RuleZ!") | 8 s | nanard's `effet()`, animated |
| Plasma | 6 s | nanard's `plasmaDC.s` |
| Snow falling and piling up on the logo, text, and a rainbow ground line | 25 s | nanard's `neige.s`, rewritten in C |
| Credits: SKK logo and scrolling text beneath JiBe's Echelon logo | 24 s | added in 2026 |

The sequence then loops indefinitely, with brief fades through black between parts.
**Controls:** Press **A** to skip to the next part (triggering its fade-out), or **START**
to exit the intro at any time.

## What Was Finished in 2026

- **Double buffering** in VRAM, with frame flips synced to VBlank (the original
  rendered directly to the visible framebuffer, using border color changes as a CPU meter).
- **Endless loop** of the entire sequence instead of freezing on the final screen.
- **Bump maps** created from JiBe's artwork, cycling once per loop: the ASCII logo rendered in
  the Amiga font (replacing the lost `TEXTURE.RAW`), followed by "DC RulZ",
  "PS2 Sucks", "ASS" and the Echelon logo (`gfx/`, converted via
  `tools/gfx2bump.py`).
- **Ripple effect**: the previously unused `t` parameter in `effet()` now drives an animated
  water ripple across the last bump frame (the math test curves were omitted).
- **Plasma colors**: restored the green and blue channels that had been commented out in `plasmaDC.s`
  (`plasma_final.s`).
- **Snow**: `neige.s` originally stopped at the obstacle handler. `neige_final.c` implements
  nanard's design notes (flakes structured as `{x, y, count, pad}`, falling in a down / right /
  down / left zigzag) and allows snow to accumulate like sand on any drawn pixel,
  including a ground line in nanard's rainbow palette positioned safely inside the TV
  overscan area.
- **Transitions**: parts fade in from and out to black over 0.5 seconds within their own
  frame budget, keeping the original part durations intact. The bump-mapping part omits fades: 
  its light enters from off-screen to reveal the image, and the transition into the ripple effect 
  remains a hard cut (starting directly from the last bump frame).
- **Music**: `menu14.s3m`, the soundtrack from nanard's Echelon trainer menu, played
  via Megan Potter's AICA S3M player (`spu.c`, `s3mplay.h`).
- **Credits**: a new sixth part displaying the SKK logo followed by upward-scrolling credits in the 
  Amiga font beneath JiBe's Echelon logo from the trainer menu (`gfx/logo_ech.sci`, converted via
  `tools/sci2rgb565.py`).
- **Part skipping**: pressing **A** skips to the next part via its normal fade-out.
- **Exit on START**: returns to dcload (via the EXIT syscall), or launches a chained executable
  appended to the binary (`nanard_disc.bin`); such as GinExit to return to a disc menu (`exit.c`, `TR_reloc.s`).
  GinExit is a small binary that returns to a Ginsu menu (the technology behind
  the multi-disk feature used from the Katana SDK).

## Build

Using [DreamSDK](https://www.dreamsdk.org/) (or any `sh-elf` toolchain), open the
DreamSDK Shell and run the following from the project root:

```bash
./build.sh
```

This produces `nanard.elf` and `nanard.bin`. From the project root, `./build.sh`
runs the same build and forwards any arguments to `make` (e.g., 
`./build.sh disc GINEXIT=...`, `./build.sh bumpmaps`), while `./clean.sh` runs
`make clean`. Because these scripts invoke `make` inside `src/`, any relative
`GINEXIT` path must be relative to `src/`.

Python 3 is only required for the optional targets below, which rely on the scripts
in `tools/` and source images in `gfx/`. All data embedded in the binary (music, height maps, logo) 
is read directly from `assets/`.

To append an exit executable (so pressing START launches it instead of returning to dcload):

```bash
make disc GINEXIT=path/to/GINEXIT.BIN
```

This generates `nanard_disc.bin`. Its intro is built with `-DKEEP_CALLER_VIDEO_MODE`: it keeps
the video mode of the menu that starts it (320x240 centred in that mode, so a PAL TV stays at 50 Hz
with black bands above and below) instead of switching to NTSC 60 Hz as the standalone build does. The exit executable is not included in this repository; 
at runtime, the intro copies it to `0x8c010000` and jumps to it.

Pre-built height maps (`assets/bump_*.raw`) are already committed to the repository. To regenerate 
them from the source images in `gfx/` (Pillow is used if installed, though not required):

```bash
make bumpmaps
```

Similarly, `make logo` regenerates `assets/logo_ech.raw` from `gfx/logo_ech.sci`, and `make clean`
removes all build artifacts.

## Run

Using [dcload-ip](https://github.com/KallistiOS/dcload-ip) on the Dreamcast:

```bash
dc-tool-ip -t <dreamcast-ip> -x nanard.elf
```

Or with dcload-serial:

```bash
dc-tool-ser -t <port> -x nanard.elf
```

## Project Structure

| Directory | Description |
|---|---|
| `src/` | Source code: C and assembly files, linker script, Makefile |
| `assets/` | Binary data embedded at build time: music, bump height maps, credits logo |
| `gfx/` | JiBe's original graphics, converted into `assets/` by `tools/` |
| `tools/` | Python asset conversion and binary packaging scripts |

| File | Description |
|---|---|
| `intro.c` | Main intro routine (completed) |
| `neige_final.c` | Snow effect (nanard's `neige.s` rewritten in C) |
| `plasma_final.s` | Plasma effect (nanard's `plasmaDC.s` with all 3 RGB channels enabled) |
| `crt0.s`, `dc.ld` | Startup code and linker script (flat binary linked at `0x8c010000`) |
| `dc.s`, `dc.h` | Video and hardware helper routines (by HeroZero and Marcus, modified by nanard) |
| `fmath.s`, `fmath.h`, `amiga.fnt.s` | nanard's floating-point math routines and Amiga bitmap font |
| `maple.s`, `maple.h`, `pad.c` | Controller input handling (nanard's Maple code from the trainer menu) |
| `exit.c`, `TR_reloc.s` | Exit handler on START (`TR_reloc.s` from the trainer menu, unmodified) |
| `spu.c`, `s3mplay.h`, `music.s`, `assets/menu14.s3m` | Audio driver and soundtrack |
| `bumpmaps.s`, `assets/bump_*.raw`, `gfx/` | Bump-map height data and source graphics |
| `credits_logo.s`, `assets/logo_ech.raw` | Echelon logo used in the credits (from `gfx/logo_ech.sci`) |
| `tools/gfx2bump.py` | Converts SCI / PNG images into 320×200 height maps |
| `tools/sci2rgb565.py` | Converts SCI images into raw RGB565 pixel data (`make logo`) |
| `tools/append_exit.py` | Appends an exit executable to the binary (`make disc`) |

## Credits

- **nanard / Volk0r** (Echelon): original code (2001)
- **DreamAgain**: restoration and completion (2026)
- **JiBe** (Echelon): graphics
- **4-mat / Anarchy**: music, `menu14.s3m` ("anarchymenu14", [Demozoo](https://demozoo.org/music/66429/))
- **Megan Potter**: AICA S3M player (credited as Dan Potter in the original notice)
- **HeroZero** and **Marcus**: `dc.s` / `dc.h` routines

## License

- nanard's original code and the files from the DreamCastIntros repository are
  released into the public domain under the [Unlicense](LICENSE), matching the
  original repository. All 2026 additions are released under the same terms.
- The AICA S3M player (`s3mplay.h`, `spu.c`) was written by Megan Potter and is distributed under the MIT
  licensing terms detailed in [`LICENSE.s3mplay`](LICENSE.s3mplay) (the original README).
- `menu14.s3m` ("anarchymenu14") was composed by 4-mat / Anarchy and is freely available on
  [Demozoo](https://demozoo.org/music/66429/). It is not covered by the Unlicense;
  it is included as-is from the original repository, and all rights remain with its author.
