#ifndef STOPNSWOP_CARTREADER_H
#define STOPNSWOP_CARTREADER_H

#include <stdint.h>
#include <stdbool.h>

// Cart Reader: Another console's cart is attached to this, so we can exchange payload info.

typedef struct {
	bool     loaded; 
	char     title[SNS_CART_TITLE_LENGTH + 1]; 
	uint8_t *save; 
	uint32_t saveSize;  
	bool     snsExists; 
	uint16_t keysStored;
	uint8_t  blocks;   
	uint8_t *payload;  
} sns_cart_t;

extern sns_cart_t snsCart[];

// Copies a cart's title from its header, stopping at the first character that isn't printable.
static inline void sns_cart_set_title(sns_cart_t *t, const uint8_t *src, int length) {
	int i = 0;
	
	while (i < length && i < SNS_CART_TITLE_LENGTH && src[i] >= 0x20 && src[i] <= 0x7E) {
		t->title[i] = src[i];
		i++;
	}
	
	t->title[i] = '\0';
}

bool sns_cart_load(int slot);   // Reads the attached cartridge and looks for a payload in its save.
bool sns_cart_unload(int slot); // Releases the cartridge from memory
bool sns_cart_import(int slot); // Adds the cartridge payload's keys to this game's payload.
bool sns_cart_export(int slot); // Adds this game's keys to the cartridge payload and writes the save back.
bool sns_cart_reset(int slot);  // Empties the cartridge payload and writes the save back.

bool sns_cart_add(int slot, uint8_t console, uint8_t game, uint8_t flag);
bool sns_cart_add_params(int slot, uint8_t console, uint8_t game, uint8_t flag, uint8_t params);
bool sns_cart_remove(int slot, uint8_t console, uint8_t game, uint8_t flag);
bool sns_cart_contains(int slot, uint8_t console, uint8_t game, uint8_t flag);
uint8_t sns_cart_get_params(int slot, uint8_t console, uint8_t game, uint8_t flag);
bool sns_cart_isfull(int slot); 

bool sns_cart_hw_attach(int slot, sns_cart_t *t);   // Checks a cart is there and fills out appropriate information.
bool sns_cart_hw_read(int slot, sns_cart_t *t, uint32_t offset, uint32_t length, uint8_t *out); // Copies length bytes of the save, from offset, to out.
bool sns_cart_hw_same(int slot);                    // Was the attached cart still the one that was loaded?
bool sns_cart_hw_write(int slot, sns_cart_t *t, uint32_t offset, uint32_t length); // Writes altered save data back.
void sns_cart_hw_detach(int slot);                  // Slot's removed, forget everything.

#endif
