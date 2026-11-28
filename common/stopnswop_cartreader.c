#include <stdlib.h>
#include "stopnswop.h"
#include "stopnswop_cartreader.h"

sns_cart_t snsCart[SNS_CART_SLOTS];
static uint8_t snsCartLoaded[SNS_CART_SLOTS][SNS_CART_MAX_BLOCKS * SNS_BLOCK_LENGTH];

static bool sns_cart_validslot(int slot) {
	return slot >= 0 && slot < SNS_CART_SLOTS;
}

static bool sns_cart_validdata(int slot) {
	if (!sns_cart_validslot(slot)) {
		return false;
	}
	
	return snsCart[slot].loaded && snsCart[slot].snsExists;
}

static bool sns_cart_write(int slot) {
	sns_cart_t *t = &snsCart[slot];
	uint32_t offset = (uint32_t)(t->payload - t->save);
	uint32_t length = (uint32_t)t->blocks * SNS_BLOCK_LENGTH;
	uint8_t now[SNS_CART_MAX_BLOCKS * SNS_BLOCK_LENGTH];
	
	if (!sns_cart_hw_same(slot) || !sns_cart_hw_read(slot, t, offset, length, now) || memcmp(now, snsCartLoaded[slot], length) != 0) {
		return false;
	}
	
	if (!sns_cart_hw_write(slot, t, offset, length)) {
		return false;
	}
	
	memcpy(snsCartLoaded[slot], t->payload, length);
	
	return true;
}

static bool sns_cart_write_or_undo(int slot, const uint8_t *undo, uint16_t undoKeys) {
	sns_cart_t *t = &snsCart[slot];
	
	if (sns_cart_write(slot)) {
		return true;
	}
	
	memcpy(t->payload, undo, (size_t)t->blocks * SNS_BLOCK_LENGTH);
	t->keysStored = undoKeys;
	
	return false;
}

static void sns_cart_find_sns(int slot) {
	sns_cart_t *t = &snsCart[slot];
	
	t->payload = sns_find_payload(t->save, t->saveSize, SNS_CART_MAX_BLOCKS, &t->blocks, &t->keysStored);
	t->snsExists = t->payload != NULL;
	
	if (t->snsExists) {
		memcpy(snsCartLoaded[slot], t->payload, (size_t)t->blocks * SNS_BLOCK_LENGTH);
	}
}

bool sns_cart_load(int slot) {
	if (!sns_cart_validslot(slot)) {
		return false;
	}
	
	sns_cart_t *t = &snsCart[slot];
	
	if (t->loaded) {
		return true;
	}
	
	if (!sns_cart_hw_attach(slot, t)) {
		return false;
	}
	
	t->loaded = true;
	
	if (t->saveSize > 0) {
		t->save = malloc(t->saveSize);
		
		if (t->save == NULL || !sns_cart_hw_read(slot, t, 0, t->saveSize, t->save)) {
			sns_cart_unload(slot);
			return false;
		}
	}
	
	sns_cart_find_sns(slot);
	
	return true;
}

bool sns_cart_unload(int slot) {
	if (!sns_cart_validslot(slot)) {
		return false;
	}
	
	sns_cart_t *t = &snsCart[slot];
	
	if (!t->loaded) {
		return false;
	}
	
	free(t->save);
	memset(t, 0, sizeof(*t));
	sns_cart_hw_detach(slot);
	
	return true;
}

bool sns_cart_import(int slot) {
	if (!sns_cart_validdata(slot)) {
		return false;
	}
	
	sns_payload_merge(snsPayload, &snsKeysStored, SNS_MAX_BLOCKS, snsCart[slot].payload, snsCart[slot].keysStored);
	
	return true;
}

bool sns_cart_export(int slot) {
	if (!sns_cart_validdata(slot)) {
		return false;
	}
	
	sns_cart_t *t = &snsCart[slot];
	uint8_t undo[SNS_CART_MAX_BLOCKS * SNS_BLOCK_LENGTH];
	uint16_t undoKeys = t->keysStored;
	
	memcpy(undo, t->payload, (size_t)t->blocks * SNS_BLOCK_LENGTH);
	sns_payload_merge(t->payload, &t->keysStored, t->blocks, snsPayload, snsKeysStored);
	
	return sns_cart_write_or_undo(slot, undo, undoKeys);
}

bool sns_cart_reset(int slot) {
	if (!sns_cart_validdata(slot)) {
		return false;
	}
	
	sns_cart_t *t = &snsCart[slot];
	uint8_t undo[SNS_CART_MAX_BLOCKS * SNS_BLOCK_LENGTH];
	uint16_t undoKeys = t->keysStored;
	
	memcpy(undo, t->payload, (size_t)t->blocks * SNS_BLOCK_LENGTH);
	sns_payload_reset(t->payload, &t->keysStored, t->blocks, SNS_CONSOLE, SNS_GAME_ID, true);
	
	return sns_cart_write_or_undo(slot, undo, undoKeys);
}

bool sns_cart_add(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_cart_validdata(slot) && sns_payload_add(snsCart[slot].payload, &snsCart[slot].keysStored, snsCart[slot].blocks, console, game, flag, 0, true);
}

bool sns_cart_add_params(int slot, uint8_t console, uint8_t game, uint8_t flag, uint8_t params) {
	return sns_cart_validdata(slot) && sns_payload_add(snsCart[slot].payload, &snsCart[slot].keysStored, snsCart[slot].blocks, console, game, flag, params, true);
}

bool sns_cart_remove(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_cart_validdata(slot) && sns_payload_remove(snsCart[slot].payload, &snsCart[slot].keysStored, snsCart[slot].blocks, console, game, flag, true);
}

uint8_t sns_cart_get_params(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_cart_validdata(slot) ? sns_payload_get_params(snsCart[slot].payload, snsCart[slot].keysStored, console, game, flag) : 0;
}

bool sns_cart_contains(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_cart_validdata(slot) && sns_payload_contains(snsCart[slot].payload, snsCart[slot].keysStored, console, game, flag);
}

bool sns_cart_isfull(int slot) {
	return sns_cart_validdata(slot) && sns_payload_isfull(snsCart[slot].keysStored, snsCart[slot].blocks);
}
