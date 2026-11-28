#include "stopnswop.h"
#include "stopnswop_rampermanence.h"

#ifndef SNS_RAM_UNCACHED
#define SNS_RAM_UNCACHED(p) (p)
#endif

#define SNS_RAM_COPY_LENGTH (SNS_MAX_BLOCKS * SNS_BLOCK_LENGTH)

bool snsLoadedExtGamePayload;

static uint8_t snsRamArea[SNS_COPIES * SNS_RAM_COPY_LENGTH] __attribute__((aligned(SNS_BLOCK_LENGTH)));

void sns_ram_write_copies(const uint8_t *copy) {
	for (uint16_t c = 0; c < SNS_COPIES; c++) {
		memcpy(SNS_RAM_UNCACHED(snsRamArea + c * SNS_RAM_COPY_LENGTH), copy, SNS_RAM_COPY_LENGTH);
	}
}

uint8_t sns_ram_load(uint8_t *at) {
	memcpy(snsPayload, at, SNS_RAM_COPY_LENGTH);
	
	uint8_t loaded = sns_payload_validblocks(snsPayload, SNS_MAX_BLOCKS);
	
	memset(snsPayload + loaded * SNS_BLOCK_LENGTH, 0, SNS_RAM_COPY_LENGTH - loaded * SNS_BLOCK_LENGTH);
	snsKeysStored = sns_payload_keycount(snsPayload, loaded);
	sns_payload_seal(snsPayload, SNS_MAX_BLOCKS, 0, SNS_MAX_BLOCKS - 1);
	snsLoadedExtGamePayload = true;
	memset(at, 0, SNS_RAM_COPY_LENGTH);
	
	return loaded;
}
