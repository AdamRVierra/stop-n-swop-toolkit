#ifndef STOPNSWOP_BLOCK_H
#define STOPNSWOP_BLOCK_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "stopnswopdefs.h"

#ifndef SNS_FUNC
#define SNS_FUNC static inline
#endif

SNS_FUNC void sns_bk_crc_pair(const uint8_t *data, size_t len, uint32_t *cs0, uint32_t *cs1) { // Calculate the checksum of a block
	uint16_t lo = 0xB3C1;
	uint16_t hi = 0x3108;
	uint8_t top = 1;
	uint8_t sd = 0;

	*cs0 = 0; 
	*cs1 = 0;

	for (uint8_t pass = 0; pass < 2; pass++) { 
		uint16_t accLo = 0;
		uint16_t accHi = 0;

		for (size_t i = 0; i < len; i++) {
			uint8_t b = pass ? data[len - 1 - i] : data[i];
			uint8_t k = sd & 0xF;
			uint16_t addLo = (uint16_t)b << (k & 7);
			uint16_t addHi = 0;

			if (k & 8) {
				addHi = addLo >> 8;
				addLo <<= 8;
			}

			uint16_t l = lo + addLo;
			uint16_t h = hi + addHi + (l < lo);

			if (h < hi) {
				top++;
			}

			lo = ((l >> 1) | (h << 15)) ^ (l << 12);
			hi = ((h >> 1) | ((uint16_t)(top & 1) << 15)) ^ ((l >> 4) | (h << 12));
			top = (top >> 1) | (l & 1);
			lo ^= hi >> 4;

			sd += pass ? 3 : 7;
			accLo ^= lo;
			accHi ^= hi;
		}

		*(pass ? cs1 : cs0) = ((uint32_t)accHi << 16) | accLo;
	}
}

SNS_FUNC void sns_write_u32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v>>24); 
	p[1] = (uint8_t)(v>>16); 
	p[2] = (uint8_t)(v>>8); 
	p[3] = (uint8_t)v;
}

SNS_FUNC uint32_t sns_read_u32(const volatile uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

SNS_FUNC bool sns_block_validchecksum(const volatile uint8_t *p) { // Does the block have a valid checksum?
	uint32_t checksum0;
	uint32_t checksum1;
	
	sns_bk_crc_pair((const uint8_t *)p, SNS_BLOCK_LENGTH - 8, &checksum0, &checksum1);
	
	return checksum0 == sns_read_u32(p + SNS_BLOCK_LENGTH - 8) && checksum1 == sns_read_u32(p + SNS_BLOCK_LENGTH - 4);
}

SNS_FUNC void sns_block_writechecksum(uint8_t *p) { // Write the correct checksum to the block
	uint32_t checksum0;
	uint32_t checksum1;
	
	sns_bk_crc_pair(p, SNS_BLOCK_LENGTH - 8, &checksum0, &checksum1);
	
	sns_write_u32(p + SNS_BLOCK_LENGTH - 8, checksum0);    
    sns_write_u32(p + SNS_BLOCK_LENGTH - 4, checksum1);  
}

SNS_FUNC bool sns_key_matches(const uint8_t *p, uint8_t console, uint8_t game, uint8_t flag) { // Check if the key you're looking for
	return p[3] == flag && p[2] == game && p[1] == console;
}

#endif
