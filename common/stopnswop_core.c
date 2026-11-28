#include "stopnswop.h"

uint8_t snsPayload[SNS_MAX_BLOCKS * SNS_BLOCK_LENGTH];
uint16_t snsKeysStored;

bool sns_add(uint8_t console, uint8_t game, uint8_t flag) {
	return sns_payload_add(snsPayload, &snsKeysStored, SNS_MAX_BLOCKS, console, game, flag, 0, true);
}

bool sns_add_params(uint8_t console, uint8_t game, uint8_t flag, uint8_t params) {
	return sns_payload_add(snsPayload, &snsKeysStored, SNS_MAX_BLOCKS, console, game, flag, params, true);
}

bool sns_remove(uint8_t console, uint8_t game, uint8_t flag) {
	return sns_payload_remove(snsPayload, &snsKeysStored, SNS_MAX_BLOCKS, console, game, flag, true);
}

uint8_t sns_get_params(uint8_t console, uint8_t game, uint8_t flag) {
	return sns_payload_get_params(snsPayload, snsKeysStored, console, game, flag);
}

bool sns_set_params(uint8_t console, uint8_t game, uint8_t flag, uint8_t params) {
	return sns_payload_set_params(snsPayload, &snsKeysStored, SNS_MAX_BLOCKS, console, game, flag, params, true);
}

bool sns_contains(uint8_t console, uint8_t game, uint8_t flag) {
	return sns_payload_contains(snsPayload, snsKeysStored, console, game, flag);
}

bool sns_isfull(void) {
	return sns_payload_isfull(snsKeysStored, SNS_MAX_BLOCKS);
}

void sns_reset() {
	sns_payload_reset(snsPayload, &snsKeysStored, SNS_MAX_BLOCKS, SNS_CONSOLE, SNS_GAME_ID, true);
}
