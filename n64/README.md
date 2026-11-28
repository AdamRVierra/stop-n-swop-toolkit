# Stop 'n' Swop Toolkit: N64

Stop 'n' Swop Toolkit is a library for Nintendo 64 games, to exchange data with cart swapping, Game Boy cartridges in a Transfer Pak, Controller Paks, and resets on a SummerCart64 or EverDrive.

This feature was originally intended for Banjo-Kazooie as early versions of N64s cached the RDRAM for 20-30 seconds after the power turned off. Later models (starting with NUS-CPU-08 of late 1999) gave approximately 1-2 seconds before clearing, making reliable swapping impossible.

The other methods work on any N64.

## Running the Example

1. *Prerequisites*:
 - N64 (NUS-CPU-01 - NUS-CPU-07). You can find this information on the bottom of your console.
 - *Banjo-Kazooie* cartridge.
 - N64 flash cart.
 - SummerCart64: any N64 works, and you can use a *Banjo-Kazooie* ROM instead of the cartridge.
 
2. *Download the example ROM under releases*
 - Download the [latest release](https://github.com/AdamRVierra/stop-n-swop-toolkit/releases/tag/N64).  
 - Add it to your flash cart, either as direct-to-boot or from a menu.
 - SummerCart64: copy `summercart/sc64menu.n64` to your SD card (replacing the old one), connect the SummerCart64 to your PC with a USB-A to USB-C cable (like a phone charging cable), and run `summercart/flash-sns-firmware.bat`. Both are the official menu and firmware, modified to keep *Stop 'n' Swop* data across resets.
 
3. *Send data to Banjo-Kazooie*
 - After opening *stopnswop_example_n64.z64*, press A to select which *Stop 'n' Swop* items you want to make available in *Banjo-Kazooie*.
 - When you're done, turn off your console, swap in your *Banjo-Kazooie* cartridge and turn your console back on within 20-30 seconds. 
 - SummerCart64 or EverDrive: press Reset instead, and load *Banjo-Kazooie* from the menu.
 
4. *Retrieving the items*
 - In *Banjo-Kazooie*, access the item(s) you've made available.
 - If you need guidance finding items, [watch this guide](https://www.youtube.com/watch?v=KkUPuP6LZog).  
 - After you've retrieved the *Stop 'n' Swop* items, turn off your console, swap in your flash cart and turn your console back on within 20-30 seconds. 
 - SummerCart64 or EverDrive: press Reset instead.
 - Load *stopnswop_example_n64.z64*.
 
5. *Processing the items*
 - If all has gone right, the menu should now display checkmarks representing the items you've collected. You've just done *Stop 'n' Swop* with *Banjo-Kazooie*, the way *Rareware* intended!

### Controls

| Button | Action |
|--------|--------|
| D-Pad / Stick left and right | Pick an item |
| A | Unlock or lock the item for *Banjo-Kazooie*, and save |
| C-Up | Load the Transfer Pak (Game Boy cartridge) or Controller Pak in that controller |
| C-Down | Unload it |
| C-Left | Import its keys into the example |
| C-Right | Export the example's keys to it |

## Building the Example
1. *Prerequisites*:
 - [Download Latest Source Code](https://github.com/AdamRVierra/stop-n-swop-toolkit/releases/tag/N64) or run ```git clone https://github.com/AdamRVierra/stop-n-swop-toolkit.git ```
 - [Install libdragon environment](https://github.com/DragonMinded/libdragon/wiki/Installing-libdragon)

2. *Building a ROM*
 - A prebuilt *ipl3_dev.z64* is already in the `ipl3` folder, so you can skip to `example/`. To build it yourself:
 - Take `ipl3/ipl3.c` and the `stopnswop` folder from this repository, copy both into *libdragon/boot/*
 - Copy the files in `../common` into *libdragon/boot/stopnswop/* as well
  - This is needed to include the payload scan into the ROM's boot process.
  - `ipl3.c` replaces libdragon's own `boot/ipl3.c`, so use the libdragon version it's made from: libdragon `trunk`, commit [`46a5958`](https://github.com/DragonMinded/libdragon/tree/46a5958fbedde02b0b26dfd50bd61a9a9807e0d3) (2025-08-22).
 - Inside libdragon/boot/, run `make clean && make`
 - Retrieve the built *ipl3_dev.z64* inside *libdragon/boot/bin/* , copy it into the `ipl3` folder.
 - Go to `example/`, run `make clean && make`
 - If all went right, you'll have your very own built `stopnswop_example_n64.z64`!

## Using the Toolkit in Your Game
Follow the [example](example/). Copy the Stop 'n' Swop lines from its [Makefile](example/Makefile) into yours, then change these for your game:
 - `SNS_DIR`: where you put the *stop-n-swop-toolkit* folder.
 - `N64_TOOLFLAGS += --header`: the path to *ipl3_dev.z64* (the prebuilt one in `ipl3/`, or your own).
 - `$(SNS_OBJS)`: add it to your game's `.elf` line.
 - `SNS_GAME_ID` in [common/stopnswop.h](../common/stopnswop.h): change it from `SNS_GAMEID_STOPNSWOP` to your game's ID. Add your game to your console's list in [common/stopnswopdefs.h](../common/stopnswopdefs.h) (e.g. `SNS_GameID_N64`), and give it its own enum for its flags (e.g. `SNS_BANJOKAZOOIE`).
 - `CFLAGS += -DSNS_USE_RAMPERMANENCE=0`, `-DSNS_USE_TRANSFERPAK=0` or `-DSNS_USE_CONTROLLERPAK=0`: leaves that sharing method out of your ROM.

Once your game's ID and flags are in, [open a pull request](https://github.com/AdamRVierra/stop-n-swop-toolkit/pulls) so other games can use them too!

## Resetting Banjo-Kazooie's SNS Data
Unfortunately, there's no way to erase what items have been unlocked or acquired. The only way is with a Gameshark.

Reset All SNS Collectibles/Locations Codes:
| Version     | Code          |
|-------------|---------------|
| NTSC-U 1.0  | 81283400 0000 |
| PAL         | 81283220 0000 |
| NTSC-U 1.1  | 81282240 0000 |
| NTSC-J      | 81282240 0000 |

## Credits
 - [libdragon team](https://github.com/DragonMinded/libdragon)
 - [SummerCart64](https://github.com/Polprzewodnikowy/SummerCart64) and [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by Polprzewodnikowy and contributors
