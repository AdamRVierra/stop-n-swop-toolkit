#include <libdragon.h>
#include "stopnswop_n64.h"
#include "stopnswop.h"
#include "stopnswop_cartreader.h"

#if SNS_USE_TRANSFERPAK

#define SNS_CART_SLOTS JOYPAD_PORT_COUNT
#define SNS_CART_MAX_BLOCKS SNS_MAX_BLOCKS_GAMEBOY

static struct gameboy_cartridge_header snsTpakHeader[JOYPAD_PORT_COUNT];

static bool sns_tpak_write_reg(joypad_port_t port, uint16_t address, uint8_t value) {
	uint8_t block[32];
	memset(block, value, sizeof(block));
	return tpak_write(port, address, block, sizeof(block)) == 0;
}

bool sns_cart_hw_attach(int slot, sns_cart_t *t) {
	if (tpak_init(slot) != 0) {
		return false;
	}
	
	if (tpak_get_cartridge_header(slot, &snsTpakHeader[slot]) != 0) {
		return false;
	}
	
	if (!tpak_check_header(&snsTpakHeader[slot])) {
		return false;
	}
	
	struct gameboy_cartridge_header *h = &snsTpakHeader[slot];
	
	sns_cart_set_title(t, h->title, sizeof(h->title));
	
	switch (h->ram_size_code) {
		case GB_RAM_8KB:   t->saveSize = 0x2000;  break;
		case GB_RAM_32KB:  t->saveSize = 0x8000;  break;
		case GB_RAM_64KB:  t->saveSize = 0x10000; break;
		case GB_RAM_128KB: t->saveSize = 0x20000; break;
		default:           t->saveSize = 0;       break;
	}
	
	return true;
}

bool sns_cart_hw_read(int slot, sns_cart_t *t, uint32_t offset, uint32_t length, uint8_t *out) {
	uint32_t start = offset & ~31u;
	uint32_t end = (offset + length + 31) & ~31u;
	int bank = -1;
	uint8_t chunk[32];
	bool ok = sns_tpak_write_reg(slot, 0x0000, 0x0A) && sns_tpak_write_reg(slot, 0x6000, 0x01);
	
	for (uint32_t a = start; a < end && a < t->saveSize && ok; a += 32) {
		if ((int)(a / 0x2000) != bank) {
			bank = a / 0x2000;
			
			if (!sns_tpak_write_reg(slot, 0x4000, bank)) {
				ok = false;
				break;
			}
		}
		
		if (tpak_read(slot, 0xA000 + (a % 0x2000), chunk, 32) != 0) {
			ok = false;
			break;
		}
		
		for (int i = 0; i < 32; i++) {
			if (a + i >= offset && a + i < offset + length) {
				out[a + i - offset] = chunk[i];
			}
		}
	}
	
	return sns_tpak_write_reg(slot, 0x0000, 0x00) && ok;
}

bool sns_cart_hw_same(int slot) {
	struct gameboy_cartridge_header now;
	
	return tpak_get_cartridge_header(slot, &now) == 0 && memcmp(&now, &snsTpakHeader[slot], sizeof(now)) == 0;
}

bool sns_cart_hw_write(int slot, sns_cart_t *t, uint32_t offset, uint32_t length) {
	uint32_t start = offset & ~31u;
	uint32_t end = (offset + length + 31) & ~31u;
	int bank = -1;
	uint8_t chunk[32];
	uint8_t check[32];
	bool ok = sns_tpak_write_reg(slot, 0x0000, 0x0A) && sns_tpak_write_reg(slot, 0x6000, 0x01);
	
	for (uint32_t a = start; a < end && a < t->saveSize && ok; a += 32) {
		uint16_t address = 0xA000 + (a % 0x2000);
		
		if ((int)(a / 0x2000) != bank) {
			bank = a / 0x2000;
			
			if (!sns_tpak_write_reg(slot, 0x4000, bank)) {
				ok = false;
				break;
			}
		}
		
		if (tpak_read(slot, address, chunk, 32) != 0) {
			ok = false;
			break;
		}
		
		for (int i = 0; i < 32; i++) {
			if (a + i >= offset && a + i < offset + length) {
				chunk[i] = t->save[a + i];
			}
		}
		
		if (tpak_write(slot, address, chunk, 32) != 0 || tpak_read(slot, address, check, 32) != 0 || memcmp(check, chunk, 32) != 0) {
			ok = false;
			break;
		}
	}
	
	return sns_tpak_write_reg(slot, 0x0000, 0x00) && ok;
}

void sns_cart_hw_detach(int slot) {
	memset(&snsTpakHeader[slot], 0, sizeof(snsTpakHeader[slot]));
}

#include "stopnswop_cartreader.c"

#endif
