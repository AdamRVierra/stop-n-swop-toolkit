#include <stdio.h>
#include <stdarg.h>
#include <libdragon.h>
#include "stopnswop/stopnswop_n64.h"
#include "stopnswop.h"
#include "stopnswop_rampermanence.h"
#include "stopnswop_cartreader.h"
#include "stopnswop_memorycard.h"
#include "stopnswop/stopnswop_bkhacks.h"

typedef struct { 
	uint16_t     collectedKey;
    uint16_t     unlockKey;
    const char  *spritePath;  
    sprite_t    *sprite; 
} SnsItemDef;

#define SNS_ITEM_COUNT 7

static SnsItemDef snsItems[SNS_ITEM_COUNT] = {
    { SNS_BANJOKAZOOIE_YELLOWEGG, SNS_BANJOKAZOOIE_YELLOWEGG_UNLOCKED,"Egg_Yellow.sprite", NULL },
    { SNS_BANJOKAZOOIE_REDEGG,    SNS_BANJOKAZOOIE_REDEGG_UNLOCKED,   "Egg_Red.sprite",    NULL },
    { SNS_BANJOKAZOOIE_GREENEGG,  SNS_BANJOKAZOOIE_GREENEGG_UNLOCKED, "Egg_Green.sprite",  NULL },
    { SNS_BANJOKAZOOIE_BLUEEGG,   SNS_BANJOKAZOOIE_BLUEEGG_UNLOCKED,  "Egg_Blue.sprite",   NULL },
    { SNS_BANJOKAZOOIE_PINKEGG,   SNS_BANJOKAZOOIE_PINKEGG_UNLOCKED,  "Egg_Pink.sprite",   NULL },
    { SNS_BANJOKAZOOIE_CYANEGG,   SNS_BANJOKAZOOIE_CYANEGG_UNLOCKED,  "Egg_Cyan.sprite",   NULL },
    { SNS_BANJOKAZOOIE_ICEKEY,    SNS_BANJOKAZOOIE_ICEKEY_UNLOCKED,   "Ice_Key.sprite",    NULL },
};

static int cursorPos = 0;
static bool dirDown[JOYPAD_PORT_COUNT];
static bool btnDown[JOYPAD_PORT_COUNT];

#define SNS_LOG_LINES 4

static char snsLog[SNS_LOG_LINES][79];

static void sns_log(const char *fmt, ...) {
	for (int i = 0; i < SNS_LOG_LINES - 1; i++) {
		strcpy(snsLog[i], snsLog[i + 1]);
	}
	
	va_list args;
	va_start(args, fmt);
	vsnprintf(snsLog[SNS_LOG_LINES - 1], sizeof(snsLog[0]), fmt, args);
	va_end(args);
}

static const char *sns_cart_name(int port) {
	return snsCart[port].title[0] ? snsCart[port].title : "Game Boy cart";
}

static int sns_count_missing(uint8_t *from, uint16_t fromKeys, uint8_t *to, uint16_t toKeys) {
	int missing = 0;
	
	for (uint16_t i = 0; i < fromKeys; i++) {
		uint8_t *k = sns_payload_key(from, i);
		
		if (!sns_payload_contains(to, toKeys, k[1], k[2], k[3])) {
			missing++;
		}
	}
	
	return missing;
}

static void sns_log_import(int port, const char *from, uint16_t before, uint8_t *payload, uint16_t keysStored) {
	int missing = sns_count_missing(payload, keysStored, snsPayload, snsKeysStored);
	
	if (snsKeysStored == before) {
		sns_log("P%d Imported nothing new from %s (payload has %d keys)", port + 1, from, snsKeysStored);
	} else {
		sns_log("P%d Imported %d new keys from %s (payload now %d keys)", port + 1, snsKeysStored - before, from, snsKeysStored);
	}
	
	if (missing > 0) {
		sns_log("P%d %d keys didn't fit: this game's payload is now full", port + 1, missing);
	}
}

static void sns_log_missing(int port, const char *to, uint8_t *payload, uint16_t keysStored) {
	int missing = sns_count_missing(snsPayload, snsKeysStored, payload, keysStored);
	
	if (missing > 0) {
		sns_log("P%d %d keys didn't fit: %s is now full", port + 1, missing, to);
	}
}

static void sns_log_cart_loaded(int port) {
	sns_cart_t *t = &snsCart[port];
	
	if (t->snsExists) {
		sns_log("P%d %s: %lu KB save, Stop 'n' Swop data (%d blocks, %d keys)", port + 1, sns_cart_name(port), (unsigned long)t->saveSize / 1024, t->blocks, t->keysStored);
	} else if (t->saveSize == 0) {
		sns_log("P%d %s: this cart has no save RAM", port + 1, sns_cart_name(port));
	} else {
		sns_log("P%d %s: %lu KB save, no Stop 'n' Swop data", port + 1, sns_cart_name(port), (unsigned long)t->saveSize / 1024);
	}
}

static void sns_log_card_loaded(int port) {
	sns_card_t *c = &snsCard[port];
	
	if (c->snsExists) {
		sns_log("P%d Controller Pak: Stop 'n' Swop note found (%d keys)", port + 1, c->keysStored);
	} else if (c->saveExists) {
		sns_log("P%d Controller Pak: Stop 'n' Swop note found, but its data isn't valid", port + 1);
	} else {
		sns_log("P%d Controller Pak: no Stop 'n' Swop note yet (C-right creates one)", port + 1);
	}
}

sprite_t * load_sprite(const char *spritePath) {
    char path[100];
	
    snprintf(path, sizeof(path), "rom:/%s", spritePath);
	
    return sprite_load(path);
}

int main(void) {
	int snsHack = -1;
	for (int i = 0; i < (int)(sizeof(snsHackRemaps) / sizeof(snsHackRemaps[0])); i++) {
		if (((volatile uint32_t *)SNS_ROMHACK_FINGERPRINT)[snsHackRemaps[i].word] == snsHackRemaps[i].value) {
			snsHack = i;
			break;
		}
	}
	
	sns_init();
	
	display_init(RESOLUTION_640x480, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE);
	dfs_init(DFS_DEFAULT_LOCATION);
	joypad_init();
	
	for (int i = 0; i < SNS_ITEM_COUNT; i++) {
		snsItems[i].sprite = load_sprite(snsItems[i].spritePath);
	}
	
	sprite_t * checkmark = load_sprite("check-mark.sprite");
	sprite_t * arrow = load_sprite("arrow.sprite");
	
	while (1) {
		surface_t* disp = display_get();
		graphics_fill_screen(disp, 0);
		graphics_draw_text(disp, 272, 20, "STOP 'N' SWOP");
		
		for (int i = 0; i < SNS_ITEM_COUNT; i++) {
			graphics_draw_sprite_trans(disp, 84 + (i * 68), 40, snsItems[i].sprite);
			
			if (sns_contains(SNS_CONSOLE_N64, SNS_GAMEID_BANJOKAZOOIE, snsItems[i].collectedKey)) {
				graphics_draw_sprite_trans(disp, 102 + (i * 68), 120, checkmark);
			}
			
			if (sns_contains(SNS_CONSOLE_N64, SNS_GAMEID_BANJOKAZOOIE, snsItems[i].unlockKey)) {
				graphics_draw_sprite_trans(disp, 102 + (i * 68), 170, checkmark);
			} 
		}
		
		graphics_draw_text(disp, 20, 130, "COLLECTED");
		graphics_draw_text(disp, 20, 180, "UNLOCK");
		
		if (snsLoadedExtGamePayload) {
			graphics_draw_text(disp, 272, 280, "DATA LOADED!");
		}
		
		if (sns_isfull()) {
			graphics_draw_text(disp, 268, 292, "PAYLOAD FULL");
		}
		
		if (snsHack >= 0) {
			char hackbuf[48];
			snprintf(hackbuf, sizeof(hackbuf), "BK HACK DETECTED: %08lX", (unsigned long)snsHackRemaps[snsHack].value);
			graphics_draw_text(disp, 220, 350, hackbuf);
		}
		
		graphics_draw_sprite_trans(disp, 102 + cursorPos * 68, 225, arrow);

		joypad_poll();
		
		JOYPAD_PORT_FOREACH(port) {
			joypad_inputs_t pinputs = joypad_get_inputs(port);
			joypad_buttons_t pressed = joypad_get_buttons_pressed(port);
			
			if (pressed.c_up) {
				if (snsCart[port].loaded || snsCard[port].loaded) {
					sns_log("P%d: already loaded (C-down unloads)", port + 1);
				} else {
					switch (joypad_get_accessory_type(port)) {
						case JOYPAD_ACCESSORY_TYPE_TRANSFER_PAK:
							if (sns_cart_load(port)) {
								sns_log_cart_loaded(port);
							} else {
								sns_log("P%d Transfer Pak: couldn't read a Game Boy cart (none in, or bad contact)", port + 1);
							}
							break;
						case JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK:
							if (sns_card_load(port)) {
								sns_log_card_loaded(port);
							} else {
								sns_log("P%d Controller Pak: couldn't read it (not formatted, or bad contact)", port + 1);
							}
							break;
						default:
							sns_log("P%d: no Transfer Pak or Controller Pak plugged in", port + 1);
							break;
					}
				}
			}
			else if (snsCart[port].loaded) {
				sns_cart_t *t = &snsCart[port];
				
				if (pressed.c_down) {
					sns_log("P%d %s: unloaded", port + 1, sns_cart_name(port));
					sns_cart_unload(port);
				}
				else if (pressed.c_left) {
					uint16_t before = snsKeysStored;
					
					if (!sns_cart_import(port)) {
						sns_log("P%d %s: no Stop 'n' Swop data to import", port + 1, sns_cart_name(port));
					} else {
						sns_log_import(port, sns_cart_name(port), before, snsCart[port].payload, snsCart[port].keysStored);
					}
				}
				else if (pressed.c_right) {
					uint16_t before = t->keysStored;
					
					if (!t->snsExists) {
						sns_log("P%d %s: no Stop 'n' Swop data to update (its own game creates it)", port + 1, sns_cart_name(port));
					} else if (sns_cart_isfull(port)) {
						sns_log("P%d %s: cart payload is full, nothing exported", port + 1, sns_cart_name(port));
					} else if (sns_cart_export(port)) {
						sns_log("P%d Exported %d new keys to %s (cart now %d keys), verified", port + 1, t->keysStored - before, sns_cart_name(port), t->keysStored);
						sns_log_missing(port, sns_cart_name(port), t->payload, t->keysStored);
					} else {
						sns_log("P%d Export to %s failed: cart swapped, or the write didn't verify", port + 1, sns_cart_name(port));
					}
				}
			}
			else if (snsCard[port].loaded) {
				sns_card_t *c = &snsCard[port];
				
				if (pressed.c_down) {
					sns_log("P%d Controller Pak: unloaded", port + 1);
					sns_card_unload(port);
				}
				else if (pressed.c_left) {
					uint16_t before = snsKeysStored;
					
					if (!sns_card_import(port)) {
						sns_log("P%d Controller Pak: no Stop 'n' Swop note to import", port + 1);
					} else {
						sns_log_import(port, "the Controller Pak", before, snsCard[port].data, snsCard[port].keysStored);
					}
				}
				else if (pressed.c_right) {
					bool hadNote = c->saveExists;
					uint16_t before = c->snsExists ? c->keysStored : 0;
					
					if (sns_card_isfull(port)) {
						sns_log("P%d Controller Pak: payload is full, nothing exported", port + 1);
					} else if (!sns_card_export(port)) {
						sns_log("P%d Controller Pak: write failed (Pak full, removed, or didn't verify)", port + 1);
					} else {
						if (!hadNote) {
							sns_log("P%d Created a Stop 'n' Swop note on the Controller Pak (%d keys), verified", port + 1, c->keysStored);
						} else {
							sns_log("P%d Exported %d new keys to the Controller Pak (now %d keys), verified", port + 1, c->keysStored - before, c->keysStored);
						}
						
						sns_log_missing(port, "the Controller Pak", c->data, c->keysStored);
					}
				}
			}
			
			if (snsCart[port].loaded || snsCard[port].loaded) {
				bool cart = snsCart[port].loaded;
				bool exists = cart ? snsCart[port].snsExists : snsCard[port].snsExists;
				bool full = cart ? sns_cart_isfull(port) : sns_card_isfull(port);
				char status[48];
				snprintf(status, sizeof(status), "P%d: %s%s%s", port + 1, cart ? snsCart[port].title : "CONTROLLER PAK", exists ? "  [SNS DATA]" : "", full ? " [FULL]" : "");
				graphics_draw_text(disp, 320 - (int)strlen(status) * 4, 300 + port * 12, status);
			}

			if (pinputs.btn.d_right || pinputs.stick_x > 60) {
				if (!dirDown[port]) {
					cursorPos++; 
					
					if (cursorPos >= SNS_ITEM_COUNT) {
						cursorPos = 0;
					}
				
					dirDown[port] = true;
				}
			}
			
			else if (pinputs.btn.d_left || pinputs.stick_x < -60) {
				if (!dirDown[port]) {
					cursorPos--; 
					
					if (cursorPos < 0) {
						cursorPos = SNS_ITEM_COUNT - 1;
					}
				
					dirDown[port] = true;
				}
			}
			else if (pinputs.btn.a) {
				if (!btnDown[port]) {
					if (sns_contains(SNS_CONSOLE_N64, SNS_GAMEID_BANJOKAZOOIE, snsItems[cursorPos].unlockKey)) {
						sns_remove(SNS_CONSOLE_N64, SNS_GAMEID_BANJOKAZOOIE, snsItems[cursorPos].unlockKey);
					} 
					else {
						sns_add(SNS_CONSOLE_N64, SNS_GAMEID_BANJOKAZOOIE, snsItems[cursorPos].unlockKey);
					}
				
					sns_flush();
				
					btnDown[port] = true;
				}
			}
			else {
				btnDown[port] = false;
				dirDown[port] = false;
			}
		}
		
		for (int i = 0; i < SNS_LOG_LINES; i++) {
			graphics_draw_text(disp, 16, 380 + i * 12, snsLog[i]);
		}
		
		display_show(disp);
	}
}
