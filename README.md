# Paperboy 2 Enhancer

A mod for the ZX Spectrum Next of the Spectrum game Paperboy 2, by D. Perry and N. Bruty for Mindscape, with 256-colour streets, hardware sprites and smooth scrolling. The game plays as the original does. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/loading.png" width="256" height="192" alt="The loading screen"> <img src="docs/screenshots/driveway.png" width="256" height="192" alt="A driveway with a pram and a dustbin"> <img src="docs/screenshots/dog.png" width="256" height="192" alt="The dog at the wooden house">

## Get the game

The game is on SPUN, the Next's package manager: [Paperboy 2 Enhancer](https://spun.nextbestnetwork.com/catalogue/btkaje). On a Next with SPUN:

```
.spun get btkaje
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/btkaje/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/paperboy_2](https://www.stalepixels.com/dev/spooge/paperboy_2/).

## Start it

Open `Paperboy2.nex` in the NextZXOS Browser. The first run downloads the original disk image through the Next's WiFi and saves it as `Paperboy2-SideB(Spectrum).dsk`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

The title stays until you press a key or the tune ends. Then 1 is the paper girl and 2 the paper boy.

## Controls

3 in the menu starts a game with these keys, and 4 lets you define others. 1 is a Kempston joystick, and 2 a Sinclair joystick.

| Key | |
|---|---|
| O, P | left, right |
| Q | faster |
| A | slower |
| SPACE | throw a paper |
| H | pause. Any key goes on |
| CAPS SHIFT + SPACE | end the game |

## The round

Deliver papers on both sides of the street, from Monday to Saturday. The map before each side shows who has a subscription. A paper goes in the mailbox. A house that gets no paper stops its subscription, and when you deliver none at all, you are fired.

What you break comes off your score at the end of the day. A bundle of papers on the pavement fills your bag. A ramp makes you jump. Each day ends with the training course.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/Paperboy2.nex` and `make release` builds `build/release/Paperboy2.nex`. The build does not need the original disk image. The tools for the pictures do, in `original/`, and they need Pillow.

[AGENTS.md](AGENTS.md) says how the program works, and [docs/map.md](docs/map.md) is the map of the original.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
