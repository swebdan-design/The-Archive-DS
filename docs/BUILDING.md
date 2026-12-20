# Building the ROM

The game is written in C against **BlocksDS v2.0.2**.

## Easiest: the official BlocksDS toolchain

1. Install BlocksDS v2.0.2 by following https://blocksds.skylyrac.net/docs/setup/ (the Wonderful Toolchain or Docker).
2. From the repo root, run:

   ```sh
   make
   ```

   This produces `the-archive.nds`.

## Without the Wonderful Toolchain (Ubuntu)

`tools/setup-toolchain-ubuntu.sh` builds a working BlocksDS from source using Ubuntu's `gcc-arm-none-eabi` plus picolibc. It applies the patches needed for gcc 13. Then run:

```sh
make BLOCKSDS=/path/to/blocksds-sdk
```

## Art and assets

- The art is SVG at 128×96 in `tools/art/` (top_XX = room scene, bot_XX = room device). Sprites are in `sprites.json`.
- `python3 tools/build_assets.py` (needs `cairosvg`, `Pillow`) renders, quantises and LZ77-compresses everything into `source/gen/assets.c`. The generated files are committed, so you only need Python if you change the art.

## Code map

| File | What it does |
|------|--------------|
| `source/main.c` | State machine: title, hero, name, story, attic, intro, play, DAW, zines, index, notebook, live, ending |
| `source/text.c` | All words: room history, goals, zines, index, story, lesson, credits |
| `source/rooms_a.c` | Rooms 0–4 |
| `source/rooms_b.c` | Rooms 5–9 |
| `source/rooms_c.c` | Rooms 10–13 |
| `source/audio.c` | Wavetable synth voices, drums, samples, echo queue, clock, mic |
| `source/gfx.c` | 8bpp bitmap drawing on both screens, font, sprites |

## Test builds

You can jump straight into a room or a state:

```sh
make EXTRA_DEFINES=-DDEVROOM=7 NAME=dev7    # start in room 7
make EXTRA_DEFINES=-DDEVSTATE=14 NAME=live  # start in the live set
```

## Running

- Emulators: melonDS (recommended) or DeSmuME.
- Hardware: copy the `.nds` to a flashcart or to TWiLight Menu++ on a DSi/3DS. The save file is `the-archive.sav` at the SD root. Without SD access the game still runs, but progress lasts only for the session.
