#include "stopnswop.h"
#include "stopnswop_memorycard.h"

sns_card_t snsCard[SNS_CARD_SLOTS];
static uint8_t snsCardData[SNS_CARD_SLOTS][SNS_CARD_DATA_SIZE];

static bool sns_card_validslot(int slot) {
	return slot >= 0 && slot < SNS_CARD_SLOTS;
}

static bool sns_card_validdata(int slot) {
	if (!sns_card_validslot(slot)) {
		return false;
	}
	
	return snsCard[slot].loaded && snsCard[slot].snsExists;
}

static void sns_card_find(int slot) {
	sns_card_t *c = &snsCard[slot];
	
	memset(c->data, 0, SNS_CARD_DATA_SIZE);
	
	if (!sns_card_hw_find(slot, c)) {
		return;
	}
	
	uint8_t valid; 

	c->snsExists = sns_find_payload(c->data, (uint32_t)c->blocks * SNS_BLOCK_LENGTH, c->blocks, &valid, &c->keysStored) == c->data;
	
	if (!c->snsExists) {
		c->keysStored = 0;
	}
}

static bool sns_card_write(int slot) {
	sns_card_t *c = &snsCard[slot];
	
	if (c->saveExists) {
		return sns_card_hw_write(slot, c);
	}
	
	return sns_card_hw_create(slot, c);
}

static bool sns_card_write_or_undo(int slot, const sns_card_t *undo, const uint8_t *undoData) {
	sns_card_t *c = &snsCard[slot];
	
	if (sns_card_write(slot)) {
		return true;
	}
	
	memcpy(c->data, undoData, SNS_CARD_DATA_SIZE);
	c->snsExists = undo->snsExists;
	c->keysStored = undo->keysStored;
	c->blocks = undo->blocks;
	
	return false;
}

bool sns_card_import(int slot) {
	if (!sns_card_validdata(slot)) {
		return false;
	}
	
	sns_payload_merge(snsPayload, &snsKeysStored, SNS_MAX_BLOCKS, snsCard[slot].data, snsCard[slot].keysStored);
	
	return true;
}

bool sns_card_export(int slot) {
	if (!sns_card_validslot(slot) || !snsCard[slot].loaded) {
		return false;
	}
	
	sns_card_t *c = &snsCard[slot];
	sns_card_t undo = *c;
	uint8_t undoData[SNS_CARD_DATA_SIZE];
	
	memcpy(undoData, c->data, SNS_CARD_DATA_SIZE);
	
	if (!c->snsExists) {
		if (!c->saveExists) {
			c->blocks = SNS_CARD_MAX_BLOCKS;
		}
		
		sns_payload_reset(c->data, &c->keysStored, c->blocks, SNS_CONSOLE, SNS_GAME_ID, true);
		c->snsExists = true;
	}
	
	sns_payload_merge(c->data, &c->keysStored, c->blocks, snsPayload, snsKeysStored);
	
	return sns_card_write_or_undo(slot, &undo, undoData);
}

bool sns_card_load(int slot) {
	if (!sns_card_validslot(slot)) {
		return false;
	}
	
	sns_card_t *c = &snsCard[slot];
	
	if (c->loaded) {
		return true;
	}
	
	if (!sns_card_hw_attach(slot)) {
		return false;
	}
	
	c->data = snsCardData[slot];
	c->loaded = true;
	sns_card_find(slot);
	
	return true;
}

bool sns_card_unload(int slot) {
	if (!sns_card_validslot(slot)) {
		return false;
	}
	
	sns_card_t *c = &snsCard[slot];
	
	if (!c->loaded) {
		return false;
	}
	
	memset(c, 0, sizeof(*c));
	sns_card_hw_detach(slot);
	
	return true;
}

bool sns_card_reset(int slot) {
	if (!sns_card_validdata(slot)) {
		return false;
	}
	
	sns_card_t *c = &snsCard[slot];
	sns_card_t undo = *c;
	uint8_t undoData[SNS_CARD_DATA_SIZE];
	
	memcpy(undoData, c->data, SNS_CARD_DATA_SIZE);
	sns_payload_reset(c->data, &c->keysStored, c->blocks, SNS_CONSOLE, SNS_GAME_ID, true);
	
	return sns_card_write_or_undo(slot, &undo, undoData);
}

bool sns_card_add(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_card_validdata(slot) && sns_payload_add(snsCard[slot].data, &snsCard[slot].keysStored, snsCard[slot].blocks, console, game, flag, 0, true);
}

bool sns_card_add_params(int slot, uint8_t console, uint8_t game, uint8_t flag, uint8_t params) {
	return sns_card_validdata(slot) && sns_payload_add(snsCard[slot].data, &snsCard[slot].keysStored, snsCard[slot].blocks, console, game, flag, params, true);
}

bool sns_card_remove(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_card_validdata(slot) && sns_payload_remove(snsCard[slot].data, &snsCard[slot].keysStored, snsCard[slot].blocks, console, game, flag, true);
}

uint8_t sns_card_get_params(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_card_validdata(slot) ? sns_payload_get_params(snsCard[slot].data, snsCard[slot].keysStored, console, game, flag) : 0;
}

bool sns_card_contains(int slot, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_card_validdata(slot) && sns_payload_contains(snsCard[slot].data, snsCard[slot].keysStored, console, game, flag);
}

bool sns_card_isfull(int slot) {
	return sns_card_validdata(slot) && sns_payload_isfull(snsCard[slot].keysStored, snsCard[slot].blocks);
}
