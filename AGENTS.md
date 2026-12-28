# Paperboy 2 Enhancer

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Paperboy2.nex`. `make release` builds `build/release/Paperboy2.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

The rules come from `docs/map.md`, which is the map of the original. The program
runs none of the original's code. It reads its tables, scripts, texts and
pictures from memory, at the original's addresses.

| Files | Where | What |
|---|---|---|
| `src/main.c`, `src/rules/state.c` | main memory | start-up, interrupt, calls from bank to bank, the state of the game |
| `src/play/flow.c`, `src/play/tune.c`, `src/rules/rules.c` | bank `play`, 16 | the order of the game, the title tune, the rules |
| `src/show/` | bank `show`, 17 | the street, the sprites, the pages of text, the panel |
| `src/setup/setup.c`, `src/sound/effects.c` | page `setup`, 31 | what is made once, before the title |

`src/game/game.h` has the table of all pages, and the calls between the banks.
A bank never calls another bank by itself: the `v_` and `s_` functions in
`main.c` do it.

- **The rules** (`rules.c`) have no hardware in them and never draw. They call the
  `v_` functions. They also compile on a computer with `-DHOST`, and
  `test/rules/lockstep.py` compares them with the original, pass by pass. Keep
  the faults of the original that the map names.
- **The original's memory.** `ORIG8(address)` reads 0xA000 to 0xFFFF, which is
  mapped at 0x0000 to 0x5FFF from the title on. So there is no ROM, and no file
  can be read, after the start-up. `window(page)` maps any other page at 0x6000.
- **Time.** A pass of the original is 3/50 of a second. `view_pass` shows it in
  even steps, one for each frame, and returns when its time is over. `clock`
  counts 300 a second at 50 Hz and at 60 Hz.
- **The street** is on Layer 2, 256x192, and scrolls. A tile of the map has a
  fixed place in it, so only the tiles that come into view are drawn. On the way
  back the tiles come from their mirrored copies.
- **Sprites** are 24x24, as four 4-bit patterns. `view.c` keeps the patterns of 32
  sprites in pattern memory and uploads the others when they appear.
- **The panel** is the tilemap, over everything else. Each cell of 8x8 has the
  colours of one group of 16. Messages over the street are tiles too.
- **Text.** `text_print` is the original's printer: `docs/map.md` has its codes.
  No text of the original is in the source: name its address.
- **Sound.** The effects are samples of one byte for each video line, made from
  the times of the original's loops. The copper writes them to the DAC, and the
  interrupt gives it the next frame. The tones of the tune are on the AY. The
  game does not stop for a sound, as the original does.

**Check a release build by itself.** The deeper search of `make release` makes
other code than `make`, and can make wrong code from a long expression in one
statement. So run `record.lua` and `replay.py`, and look at the pages of
`pages.lua`, on each release. A wrong place comes right when the statement is
split in two.

### Pictures

`tools/art/` has the programs that paint the pictures: `tiles.py`, `sprites.py`,
`panel.py` and `loading.py`. They read the shapes from `original/` and need
Pillow. To change a colour, change the program, then:

```
python3 tools/art/tiles.py
tools/masks.py palette world art/tiles/0.png
tools/masks.py make tiles parts
```

The sets are `world` for the tiles, `things` for the sprites, `panel` and
`loading`. `tiles.py` also writes `src/game/colours.h`, the colours of the text.
The colours of a sprite are one group of 16 in `things`, and colour 3 of each
group is the transparent one. That is so in `panel` too.

### Tests

`test/README.md` says what each test needs and checks.
