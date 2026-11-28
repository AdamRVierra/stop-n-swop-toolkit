#ifndef STOPNSWOP_BOOT_H
#define STOPNSWOP_BOOT_H

// Every toolkit function the boot code uses is forced inline, so code running from ROM never calls into DMEM.
#define SNS_FUNC static inline __attribute__((always_inline))

#include "stopnswop_n64.h"
#include "stopnswop.h"

// Empties the payload kept at SNS_ORIGIN. Call when boot found no payload, so old blocks can't join a later one.
__attribute__((far, noinline, section(".snsrom")))
static void sns_clear_origin(void) {
    volatile uint32_t *p = (volatile uint32_t *)SNS_ORIGIN;

    for (int i = 0; i < SNS_ORIGIN_LENGTH / 4; i++)
        p[i] = 0;
}

// Adds the keys of the payload at src (block 0 plus the valid blocks right after it) to the payload at SNS_ORIGIN. Merges all data
__attribute__((far, noinline, section(".snsrom")))
static void sns_merge_payload(const volatile uint8_t *src, const volatile uint8_t *limit, int reset, const volatile uint8_t *prev) {
    uint8_t *origin = (uint8_t *)SNS_ORIGIN;
    uint32_t room = (uint32_t)(limit - src) / SNS_BLOCK_LENGTH;
    uint8_t blocks = sns_payload_validblocks((uint8_t *)src, room < SNS_MAX_BLOCKS ? room : SNS_MAX_BLOCKS);
    uint16_t keys;

    if (prev) {
        const volatile uint32_t *a = (const volatile uint32_t *)src;
        const volatile uint32_t *b = (const volatile uint32_t *)prev;
        int i = 0;

        while (i < blocks * (SNS_BLOCK_LENGTH / 4) && a[i] == b[i])
            i++;

        if (i == blocks * (SNS_BLOCK_LENGTH / 4))
            return;
    }

    if (reset)
        sns_clear_origin();

    keys = sns_payload_keycount(origin, SNS_MAX_BLOCKS);
    sns_payload_merge(origin, &keys, SNS_MAX_BLOCKS, (uint8_t *)src, sns_payload_keycount((uint8_t *)src, blocks));
}

// Checks a block's checksums. 
__attribute__((far, noinline, section(".snsrom")))
static bool sns_boot_validchecksum(const volatile uint8_t *p) {
    return sns_block_validchecksum(p);
}

// Call this early in the boot process to catch SNS payloads and store them in a safe area.
static inline int sns_scan(uint32_t start, int memsize, int found) {
    volatile uint8_t  *p   = (volatile uint8_t *)(start); 
    volatile uint8_t  *limit = p + memsize;
    volatile uint8_t  *prev = 0;

    for (; p + SNS_BLOCK_LENGTH <= limit; p += SNS_BLOCK_LENGTH) {
        if (*(volatile uint32_t *)p == SNS_MAGIC && sns_boot_validchecksum(p)) {
            if ((uint32_t)p == SNS_ORIGIN) {
                if (found == 0) found = 1; // the payload already saved by an earlier boot stage
            } else {
                sns_merge_payload(p, limit, found != 2, prev); // first fresh payload starts SNS_ORIGIN over
                prev = p;
                found = 2;
            }
        }
    }

    return found;
}

// Runs from ROM. Call on every boot, before the scan and before RAM is cleared, so it is never left over from an earlier boot.
__attribute__((far, noinline, section(".snsrom")))
static void sns_save_fingerprint(void) {
    volatile uint32_t *fp = (volatile uint32_t *)SNS_ROMHACK_FINGERPRINT;

    fp[0] = *(volatile uint32_t *)SNS_BK_CORE2_START;
    fp[1] = *(volatile uint32_t *)SNS_BK_CORE2_CRC1;
}

#endif
