#include <debug.h>
#include <unistd.h>
#include "stopnswop.h"

#if SNS_USE_RAMPERMANENCE

#include "stopnswop_rampermanence.c"

__attribute__((noinit, used)) uint8_t snsOriginReserved[SNS_ORIGIN_LENGTH];

static bool sns_key_bk_unlock(const uint8_t *p) {
	return p[1] == SNS_CONSOLE_N64 && p[2] == SNS_GAMEID_BANJOKAZOOIE && p[3] >= SNS_BANJOKAZOOIE_YELLOWEGG_UNLOCKED && p[3] <= SNS_BANJOKAZOOIE_ICEKEY_UNLOCKED;
}

static void sns_bk_swap_in(uint8_t *payload, uint16_t i, uint16_t *slot) {
	uint8_t key[4];
	
	while (*slot < SNS_BLOCK_KEYS - 1 && sns_key_bk_unlock(sns_payload_key(payload, *slot))) {
		(*slot)++;
	}
	
	if (*slot >= SNS_BLOCK_KEYS - 1) {
		return;
	}
	
	memcpy(key, sns_payload_key(payload, i), 4);
	memcpy(sns_payload_key(payload, i), sns_payload_key(payload, *slot), 4);
	memcpy(sns_payload_key(payload, *slot), key, 4);
	(*slot)++;
}

static void sns_bk_unlock_first(uint8_t *payload, uint8_t blocks) {
	uint16_t slot = 0;
	
	if (sns_key_bk_unlock(sns_payload_key(payload, SNS_BLOCK_KEYS - 1))) {
		sns_bk_swap_in(payload, SNS_BLOCK_KEYS - 1, &slot);
	}
	
	for (uint16_t i = SNS_BLOCK_KEYS; i < blocks * SNS_BLOCK_KEYS && sns_read_u32(sns_payload_key(payload, i)) != 0; i++) {
		if (sns_key_bk_unlock(sns_payload_key(payload, i))) {
			sns_bk_swap_in(payload, i, &slot);
		}
	}
}

void sns_flush() {
	uint8_t copy[SNS_RAM_COPY_LENGTH];
	
	memcpy(copy, snsPayload, SNS_RAM_COPY_LENGTH);
	sns_bk_unlock_first(copy, SNS_MAX_BLOCKS); 
	sns_payload_seal(copy, SNS_MAX_BLOCKS, 0, SNS_MAX_BLOCKS - 1);
	sns_ram_write_copies(copy);
	
	if (SNS_PHYS(sbrk(0)) <= SNS_PHYS(SNS_ORIGIN)) {
		memcpy((uint8_t *)SNS_ORIGIN, copy, SNS_RAM_COPY_LENGTH);
	}
}

void sns_init(void) {
	assertf(((uintptr_t)snsOriginReserved & 0x1FFFFFFFu) == (SNS_ORIGIN & 0x1FFFFFFFu),
		"Stop 'n' Swop: the payload area isn't reserved at %08lX. Add this to the game's Makefile:\n"
		"LDFLAGS += --section-start=.noinit.snsOriginReserved=0x801FFC00", (unsigned long)SNS_ORIGIN);

	snsLoadedExtGamePayload = false;
	snsKeysStored = 0;
	
	uint8_t *origin = (uint8_t *)SNS_ORIGIN;
	
	if (sns_read_u32(origin) == SNS_MAGIC && sns_block_validchecksum(origin)) {
		sns_ram_load(origin);
		return;
	}

	sns_reset();
}

void sns_payloadtest() {
	sns_reset();
	sns_add(SNS_CONSOLE_N64, SNS_GAMEID_BANJOKAZOOIE, SNS_BANJOKAZOOIE_REDEGG);
	sns_flush();
	
	uint8_t *origin = (uint8_t *)SNS_ORIGIN;
	memcpy(origin, (uint8_t*)snsPayload, SNS_BLOCK_LENGTH);
}

#endif
