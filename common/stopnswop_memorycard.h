#ifndef STOPNSWOP_MEMORYCARD_H
#define STOPNSWOP_MEMORYCARD_H

#include <stdint.h>
#include <stdbool.h>

// Memory card: Exchange of payload info through a memory card. 

typedef struct {
	bool     loaded; 
	bool     saveExists;
	bool     snsExists;
	uint16_t keysStored;
	uint8_t  blocks;
	uint8_t *data;
} sns_card_t;

extern sns_card_t snsCard[];

bool sns_card_load(int slot); // Loads the card into memory
bool sns_card_unload(int slot); // Removes it from memory
bool sns_card_import(int slot); // Adds the memory card payload's keys to this game's payload.
bool sns_card_export(int slot); // Adds this game's keys to the memory card payload and writes it, creating the save if needed.
bool sns_card_reset(int slot);  // Empties the memory card payload and writes it.

bool sns_card_add(int slot, uint8_t console, uint8_t game, uint8_t flag);
bool sns_card_add_params(int slot, uint8_t console, uint8_t game, uint8_t flag, uint8_t params);
bool sns_card_remove(int slot, uint8_t console, uint8_t game, uint8_t flag);
bool sns_card_contains(int slot, uint8_t console, uint8_t game, uint8_t flag);
uint8_t sns_card_get_params(int slot, uint8_t console, uint8_t game, uint8_t flag);
bool sns_card_isfull(int slot); 

// What each console's memory card system file must provide before it includes stopnswop_memorycard.c

bool sns_card_hw_attach(int slot);                 
bool sns_card_hw_find(int slot, sns_card_t *c);  
bool sns_card_hw_create(int slot, sns_card_t *c);
bool sns_card_hw_write(int slot, sns_card_t *c);
void sns_card_hw_detach(int slot);

#endif
