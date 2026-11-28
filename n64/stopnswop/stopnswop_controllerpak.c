#include <libdragon.h>
#include <joybus_accessory.h>
#include "stopnswop_n64.h"
#include "stopnswop.h"
#include "stopnswop_memorycard.h"

#if SNS_USE_CONTROLLERPAK
#define SNS_CPAK_PAGES      (SNS_MAX_BLOCKS / 2)

#define SNS_CARD_SLOTS      JOYPAD_PORT_COUNT
#define SNS_CARD_MAX_BLOCKS SNS_MAX_BLOCKS
#define SNS_CARD_DATA_SIZE  (SNS_CPAK_PAGES * MEMPAK_BLOCK_SIZE)

#define SNS_CPAK_GAME_CODE  "SNS"
#define SNS_CPAK_REGION     'E'
#define SNS_CPAK_PUBLISHER  "RW"

#define SNS_CPAK_NOTE(id)  (0x300 + (id) * 32)

#define SNS_CPAK_VENDOR    (((uint32_t)SNS_CPAK_GAME_CODE[0] << 16) | ((uint32_t)SNS_CPAK_GAME_CODE[1] << 8) | (uint32_t)SNS_CPAK_GAME_CODE[2])
#define SNS_CPAK_PUBLISHER_ID (((uint16_t)SNS_CPAK_PUBLISHER[0] << 8) | (uint16_t)SNS_CPAK_PUBLISHER[1])

static entry_structure_t snsCpakEntry[JOYPAD_PORT_COUNT];

bool sns_card_hw_attach(int slot) {
	return joypad_get_accessory_type(slot) == JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK && validate_mempak(slot) == 0;
}

bool sns_card_hw_find(int slot, sns_card_t *c) {
	memset(&snsCpakEntry[slot], 0, sizeof(snsCpakEntry[slot]));

	for (int i = 0; i < 16; i++) {
		entry_structure_t entry;
		
		if (get_mempak_entry(slot, i, &entry) != 0 || !entry.valid) {
			continue;
		}
		
		if (entry.vendor != SNS_CPAK_VENDOR || entry.region != SNS_CPAK_REGION || entry.game_id != SNS_CPAK_PUBLISHER_ID) {
			continue;
		}
		
		if (entry.blocks > SNS_CPAK_PAGES) {
			continue;
		}
		
		c->saveExists = true;
		c->blocks = SNS_CARD_MAX_BLOCKS; 
		snsCpakEntry[slot] = entry;
		break;
	}
	
	if (!c->saveExists) {
		return false;
	}
	
	return read_mempak_entry_data(slot, &snsCpakEntry[slot], c->data) == 0;
}

bool sns_card_hw_create(int slot, sns_card_t *c) {
	entry_structure_t entry;
	uint8_t note[32];
	uint8_t check[SNS_CARD_DATA_SIZE];
	
	memset(&entry, 0, sizeof(entry));
	entry.blocks = SNS_CPAK_PAGES;
	entry.region = SNS_CPAK_REGION;
	strcpy(entry.name, SNS_SAVE_NAME);
	
	if (write_mempak_entry_data(slot, &entry, c->data) != 0) {
		return false;
	}
	
	uint16_t address = SNS_CPAK_NOTE(entry.entry_id);
	
	bool ok = joybus_accessory_read(slot, address, note) == 0;
	
	if (ok) {
		memcpy(note, SNS_CPAK_GAME_CODE, 3);
		note[3] = SNS_CPAK_REGION;
		memcpy(note + 4, SNS_CPAK_PUBLISHER, 2);
		
		ok = joybus_accessory_write(slot, address, note) == 0
			&& get_mempak_entry(slot, entry.entry_id, &snsCpakEntry[slot]) == 0
			&& read_mempak_entry_data(slot, &snsCpakEntry[slot], check) == 0
			&& memcmp(check, c->data, SNS_CARD_DATA_SIZE) == 0;
	}
	
	if (!ok) {
		delete_mempak_entry(slot, &entry);
		return false;
	}
	
	c->saveExists = true;
	
	return true;
}

static bool sns_cpak_move_note(int slot, uint8_t from, uint8_t to) {
	uint8_t note[32];
	uint8_t empty[32];
	
	memset(empty, 0, sizeof(empty));
	
	if (joybus_accessory_read(slot, SNS_CPAK_NOTE(from), note) != 0 || joybus_accessory_write(slot, SNS_CPAK_NOTE(to), note) != 0) {
		return true;
	}
	
	if (joybus_accessory_write(slot, SNS_CPAK_NOTE(from), empty) == 0) {
		snsCpakEntry[slot].entry_id = to;
		return true;
	}
	
	return joybus_accessory_write(slot, SNS_CPAK_NOTE(to), empty) == 0;
}

bool sns_card_hw_write(int slot, sns_card_t *c) {
	entry_structure_t old = snsCpakEntry[slot];
	entry_structure_t now;

	if (get_mempak_entry(slot, old.entry_id, &now) != 0 || !now.valid) {
		return false;
	}
	
	if (now.vendor != old.vendor || now.game_id != old.game_id || now.region != old.region) {
		return false;
	}
	
	if (!sns_card_hw_create(slot, c)) {
		return false;
	}
	
	if (delete_mempak_entry(slot, &now) != 0) {
		delete_mempak_entry(slot, &snsCpakEntry[slot]);
		snsCpakEntry[slot] = old;
		return false;
	}
	
	return snsCpakEntry[slot].entry_id == old.entry_id || sns_cpak_move_note(slot, snsCpakEntry[slot].entry_id, old.entry_id);
}

void sns_card_hw_detach(int slot) {
	memset(&snsCpakEntry[slot], 0, sizeof(snsCpakEntry[slot]));
}

#include "stopnswop_memorycard.c"

#endif
