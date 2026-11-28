#ifndef STOPNSWOP_PAYLOAD_H
#define STOPNSWOP_PAYLOAD_H

#include "stopnswop_block.h"

// Key i of a payload. Keys fill block 0 first, then block 1, and so on.
SNS_FUNC uint8_t *sns_payload_key(uint8_t *payload, uint16_t i) {
	return payload + (i / SNS_BLOCK_KEYS) * SNS_BLOCK_LENGTH + 4 + (i % SNS_BLOCK_KEYS) * 4;
}

// Writes the magic and checksums of blocks first to last (blocks is how many the payload has).
SNS_FUNC void sns_payload_seal(uint8_t *payload, uint8_t blocks, uint8_t first, uint8_t last) {
	for (uint8_t b = first; b <= last && b < blocks; b++) {
		uint8_t *p = payload + b * SNS_BLOCK_LENGTH;
		
		sns_write_u32(p, SNS_BLOCK_MAGIC(b));
		sns_block_writechecksum(p);
	}
}

// Index of a key in the payload, or -1 if it ain't there.
SNS_FUNC int16_t sns_payload_find(uint8_t *payload, uint16_t keysStored, uint8_t console, uint8_t game, uint8_t flag) {
	for (uint16_t i = 0; i < keysStored; i++) {
		if (sns_key_matches(sns_payload_key(payload, i), console, game, flag)) {
			return i;
		}
	}
	
	return -1;
}

// Is the key in the payload or not?
SNS_FUNC bool sns_payload_contains(uint8_t *payload, uint16_t keysStored, uint8_t console, uint8_t game, uint8_t flag) {
	return sns_payload_find(payload, keysStored, console, game, flag) >= 0;
}

// Add a key to the payload
SNS_FUNC bool sns_payload_add(uint8_t *payload, uint16_t *keysStored, uint8_t blocks, uint8_t console, uint8_t game, uint8_t flag, uint8_t params, bool writeChecksum) {
	if (*keysStored >= blocks * SNS_BLOCK_KEYS || (console | game | flag) == 0 || sns_payload_contains(payload, *keysStored, console, game, flag)) {
		return false;
	}
	
	uint8_t b = *keysStored / SNS_BLOCK_KEYS;
	uint8_t *p = sns_payload_key(payload, *keysStored);
	
	p[0] = params;
	p[1] = console;
	p[2] = game;
	p[3] = flag;
	(*keysStored)++;
	
	if (writeChecksum) {
		sns_payload_seal(payload, blocks, b, b);
	}
	
	return true;
}

// Remove a key from the payload
SNS_FUNC bool sns_payload_remove(uint8_t *payload, uint16_t *keysStored, uint8_t blocks, uint8_t console, uint8_t game, uint8_t flag, bool writeChecksum) {
	int16_t i = sns_payload_find(payload, *keysStored, console, game, flag);
	
	if (i < 0) {
		return false;
	}
	
	for (uint16_t j = i; j + 1 < *keysStored; j++) {
		memcpy(sns_payload_key(payload, j), sns_payload_key(payload, j + 1), 4);
	}
	
	sns_write_u32(sns_payload_key(payload, *keysStored - 1), 0);
	(*keysStored)--;
	
	if (writeChecksum) {
		sns_payload_seal(payload, blocks, i / SNS_BLOCK_KEYS, *keysStored / SNS_BLOCK_KEYS); // Every key after i moved back one.
	}
	
	return true;
}

// Get the parameters of a key from the payload
SNS_FUNC uint8_t sns_payload_get_params(uint8_t *payload, uint16_t keysStored, uint8_t console, uint8_t game, uint8_t flag) {
	int16_t i = sns_payload_find(payload, keysStored, console, game, flag);
	
	return i < 0 ? 0 : sns_payload_key(payload, i)[0];
}

// Set the parameters of a key from the payload
SNS_FUNC bool sns_payload_set_params(uint8_t *payload, uint16_t *keysStored, uint8_t blocks, uint8_t console, uint8_t game, uint8_t flag, uint8_t params, bool writeChecksum) {
	int16_t i = sns_payload_find(payload, *keysStored, console, game, flag);
	
	if (i < 0) {
		return sns_payload_add(payload, keysStored, blocks, console, game, flag, params, writeChecksum);
	}
	
	sns_payload_key(payload, i)[0] = params;
	
	if (writeChecksum) {
		sns_payload_seal(payload, blocks, i / SNS_BLOCK_KEYS, i / SNS_BLOCK_KEYS);
	}
	
	return true;
}

// Reset a payload
SNS_FUNC void sns_payload_reset(uint8_t *p, uint16_t *keysStored, uint8_t blocks, uint8_t console, uint8_t gameID, bool writeChecksum) {
	memset(p, 0, blocks * SNS_BLOCK_LENGTH);
	sns_write_u32(p, SNS_MAGIC);
	
	*keysStored = 0;
	
	sns_payload_add(p, keysStored, blocks, console, SNS_GAMEID_CHECKGAME, gameID, 0, false);
	
	if (writeChecksum) {
		sns_payload_seal(p, blocks, 0, blocks - 1);
	}
}

// Is the payload full?
SNS_FUNC bool sns_payload_isfull(uint16_t keysStored, uint8_t blocks) {
	return keysStored >= blocks * SNS_BLOCK_KEYS;
}

// Merges data from two payloads
SNS_FUNC uint16_t sns_payload_merge(uint8_t *dst, uint16_t *dstKeysStored, uint8_t dstBlocks, uint8_t *src, uint16_t srcKeysStored) {
	uint16_t first = *dstKeysStored;
	uint16_t added = 0;
	
	for (uint16_t i = 0; i < srcKeysStored; i++) {
		uint8_t *p = sns_payload_key(src, i);
		
		if (sns_payload_add(dst, dstKeysStored, dstBlocks, p[1], p[2], p[3], p[0], false)) {
			added++;
		}
	}
	
	if (added) {
		sns_payload_seal(dst, dstBlocks, first / SNS_BLOCK_KEYS, (*dstKeysStored - 1) / SNS_BLOCK_KEYS);
	}
	
	return added;
}

// How many blocks a payload found in memory has: block 0 (the caller must have checked it) plus each valid block after it.
SNS_FUNC uint8_t sns_payload_validblocks(uint8_t *payload, uint8_t blocks) {
	uint8_t valid = 1;
	
	while (valid < blocks) {
		uint8_t *p = payload + valid * SNS_BLOCK_LENGTH;
		
		if (sns_read_u32(p) != SNS_BLOCK_MAGIC(valid)) {
			break;
		}
		
		if (!sns_block_validchecksum(p)) {
			break;
		}
		
		valid++;
	}
	
	return valid;
}

// Counts the keys in the payload's blocks.
SNS_FUNC uint16_t sns_payload_keycount(uint8_t *payload, uint8_t blocks) {
	uint8_t valid = sns_payload_validblocks(payload, blocks);
	uint16_t keysStored = 0;
	
	while (keysStored < valid * SNS_BLOCK_KEYS && sns_read_u32(sns_payload_key(payload, keysStored)) != 0) {
		keysStored++;
	}
	
	return keysStored;
}

// Returns the first valid block 0 in data or null if it isn't there.
SNS_FUNC uint8_t *sns_find_payload(uint8_t *data, uint32_t size, uint8_t maxBlocks, uint8_t *blocks, uint16_t *keysStored) {
	for (uint32_t i = 0; i + SNS_BLOCK_LENGTH <= size; i++) {
		uint8_t *p = data + i;
		uint8_t fit = maxBlocks;
		
		if (sns_read_u32(p) != SNS_MAGIC || !sns_block_validchecksum(p)) {
			continue;
		}
		
		if ((size - i) / SNS_BLOCK_LENGTH < fit) {
			fit = (size - i) / SNS_BLOCK_LENGTH;
		}
		
		*blocks = sns_payload_validblocks(p, fit);
		*keysStored = sns_payload_keycount(p, *blocks);
		
		return p;
	}
	
	return NULL;
}

#endif
