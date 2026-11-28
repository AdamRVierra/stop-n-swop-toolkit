#ifndef STOPNSWOP_RAMPERMANENCE_H
#define STOPNSWOP_RAMPERMANENCE_H

#include <stdbool.h>
#include <stdint.h>

// RAM Permanence: the payload is left in RAM, where it survives a reset into the next game.

extern bool     snsLoadedExtGamePayload; // True if was able to successfully load a payload from another game.

void sns_init(); // Retrieves the scanned Stop 'n' Swop Data
void sns_flush(); // Clone the payload data around the RAM, so the next game has many chances to find it. 

uint8_t sns_ram_load(uint8_t *at);              // Loads the payload into snsPayload (valid blocks only, sealed) and clears. Returns how many blocks were valid.
void sns_ram_write_copies(const uint8_t *copy); // Writes SNS_COPIES copies of a sealed payload, for the next game to find.

#endif
