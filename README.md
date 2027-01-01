# pico-intellivision

[En español](README.es.md)

The Mattel Intellivision on an RP2350, for pico-bootLoader, with the speech of the Intellivoice and the ECS. 28 cartridges were tried.

<img src="docs/intellivision.png" width="400"> 

## Hardware

A **Waveshare RP2350-PiZero** (HW_CONFIG 7) with 8 MB of PSRAM soldered on, with [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader). It is the only board it has been tried on. The code also compiles for Frank's HSTX boards, where nobody has tried it yet.

The picture goes to HDMI, or to an ILI9341 panel when one is connected: [wiring and touch](https://github.com/SolverTwins/pico-bootLoader-extra/blob/main/docs/SCREEN.md).

> **Overclock: read this first.** The program runs the RP2350 at 504 MHz and 1.70 V. That voltage is far outside its specification and can damage the board in the long run. Not every chip starts at that speed. And not every screen shows the picture: some do it well, on others it shakes or drops out, and some televisions show nothing at all. You use it at your own risk; a heatsink helps with the heat, not with the voltage.

## Version 0.11

- **About**, in the settings, and the day and the hour the program was made.

**It has not been tried on a board yet**, only on a PC and, some programs, in a simulator of the board. The sources of the version before it are in the history, and those of 0.9.6 in the branch `v0.9.6`.

Since 0.10:

- **About**, in the settings: the machine, with games moving on its screen, and who made each part. The idea and the style are Frank Hoedemakers'.

## Installing

1. Set up the card with [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader).
2. The easy way is the complete package of [pico-bootLoader-extra](https://github.com/SolverTwins/pico-bootLoader-extra/releases): it has this program, its picture in the menu, and a script for Windows that copies your own games to their folders.
3. By hand: copy the `.uf2` to `/emu/7` on the card and add its line to `/emu/console.txt`:

```
picoIntellivision;intv;Intellivision
```

## Files on the card

| File | Where |
|---|---|
| `exec.bin` and `grom.bin`, the ROMs of the console | `/BIOS` |
| `sp0256-012.bin`: the speech, only for Intellivoice games | `/BIOS` |
| `ecs.bin`, or `ecs_rom.20`, `.70` and `.e0`: only for the few ECS games | `/BIOS` |
| Cartridges: `.int`, `.bin`, `.rom`, `.itv`, or a `.zip` with one | `/roms/INTV` |

## Controls

| Pad | Intellivision |
|---|---|
| D-pad | Disc |
| A | Upper action button |
| B, X | Lower left and lower right action buttons |
| START | Enter |
| L | 1 |
| SELECT | Shows the keypad: the d-pad moves, A types |
| SELECT + START | Settings, and leaving the game |
| START + A | Pictures per second |

## State

Played on the RP2350-PiZero by Jose on 31 December 2026. On a PC, 28 of 29 cartridges start; the other, *Dreadnaught Factor [a1]*, is a bad dump and its other versions work. Nearly every game asks something at the start: 1 and Enter. If a game does not listen, change *Controller* in the settings, as some use the right one.

## Something wrong?

[Open an issue](https://github.com/SolverTwins/pico-intellivision/issues/new/choose) and say which game, what happens and what START + A shows. Every program has its own list, so a fault can be followed one game at a time.

## Building

```sh
./prepare.sh        # once: fetches pico_shared, pico_lib and tusb_xinput and applies patches/
./bld.sh -2 -b -c 7
```

`PICO_SDK_PATH` and `PICO_PIO_USB_PATH` must be set. Used here: Pico SDK 2.3.1, Pico-PIO-USB `506fd82`, arm-none-eabi-gcc 13.2.1. The `.uf2` for the boot loader comes out in `releases_bl/`.

## Credits and licence

The menu, the settings, the display, the controllers and the SD card code are **Frank Hoedemakers'** [pico_shared](https://github.com/PicoPlus-devel/pico_shared) and [pico_lib](https://github.com/PicoPlus-devel/pico_lib). Without his work, shared with everybody, this would not exist.

It follows MAME's drivers, by Frank Palazzolo, Kyle Davis, Joe Zbiciak and Tim Lindner. `sp0256.c` is a port of MAME's, GPL-2.0-or-later.

GPL v3 ([LICENSE](LICENSE)); parts keep the licences of their authors, named in the files. Written with Anthropic Claude. No ROMs, BIOS files or discs are included.
