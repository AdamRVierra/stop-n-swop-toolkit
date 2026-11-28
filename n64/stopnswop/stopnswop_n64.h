#ifndef STOPNSWOP_N64_H
#define STOPNSWOP_N64_H

#define SNS_CONSOLE SNS_CONSOLE_N64 
#define SNS_MAX_BLOCKS SNS_MAX_BLOCKS_N64 
#define SNS_CART_TITLE_LENGTH 16 // Game Boy titles: the Transfer Pak reads Game Boy carts.

#ifndef SNS_USE_RAMPERMANENCE
#define SNS_USE_RAMPERMANENCE 1 
#endif

#ifndef SNS_USE_TRANSFERPAK
#define SNS_USE_TRANSFERPAK 1 
#endif

#ifndef SNS_USE_CONTROLLERPAK
#define SNS_USE_CONTROLLERPAK 1
#endif

#define SNS_COPIES			100 
#define SNS_ROMHACK_FINGERPRINT 0xA0000370u
#define SNS_BK_CORE2_START      0xA03FFE10u
#define SNS_BK_CORE2_CRC1       0xA0379B90u

#define SNS_RAM_UNCACHED(p) ((uint8_t *)((uintptr_t)(p) | 0x20000000u))

// Where IPL3 leaves the payload for the game: all SNS_MAX_BLOCKS blocks together, ending at the 2 MB mark.
#define SNS_ORIGIN          0xA01FFC00u
#define SNS_ORIGIN_LENGTH   (SNS_MAX_BLOCKS * SNS_BLOCK_LENGTH)

// sns_flush writes the payload to SNS_ORIGIN too (for a real cart booted by its own IPL3)
#define SNS_PHYS(p)         ((uintptr_t)(p) & 0x1FFFFFFFu)

void sns_payloadtest(); // Simulate owning a red egg from Banjo-Kazooie.

#endif
