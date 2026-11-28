#ifndef STOPNSWOP_H
#define STOPNSWOP_H

#include "stopnswop_payload.h"

#define SNS_GAME_ID			SNS_GAMEID_STOPNSWOP // Your game's SNS ID, from your console's list in stopnswopdefs.h. Your console is SNS_CONSOLE in your platform's .c file.

extern uint8_t  snsPayload[]; // Payload represented as bytes: SNS_MAX_BLOCKS blocks, each with its magic, keys and two checksums.
extern uint16_t snsKeysStored; // Total amount of keys currently occupying the payload stack.

void sns_reset(); // Creates a new empty payload
bool sns_add(uint8_t console, uint8_t game, uint8_t flag); // Add a key to the payload. Returns false if the stack is full.
bool sns_add_params(uint8_t console, uint8_t game, uint8_t flag, uint8_t params); // Add a key to the payload with parameters.
bool sns_remove(uint8_t console, uint8_t game, uint8_t flag); // Removes a key from the payload. Returns false if key isn't found.
bool sns_contains(uint8_t console, uint8_t game, uint8_t flag); // Returns true if the payload contains a key.
uint8_t sns_get_params(uint8_t console, uint8_t game, uint8_t flag); // Get the parameters associated with the key. Returns 0 if not found.
bool sns_set_params(uint8_t console, uint8_t game, uint8_t flag, uint8_t params); // Change a key's parameters, adding the key if it isn't there. Returns false if it isn't there and the stack is full.
bool sns_isfull(void); // Returns true if the payload has no room for more keys.

#endif
