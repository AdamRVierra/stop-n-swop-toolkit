BUILD_DIR := build

include $(N64_INST)/include/n64.mk

SNS_DIR := ../..
include $(SNS_DIR)/n64/stopnswop/stopnswop.mk

# Sharing methods (1 = included, 0 = left out of the ROM). The example needs all three; defaults are in ../stopnswop/stopnswop_n64.h.
#CFLAGS += -DSNS_USE_RAMPERMANENCE=0
#CFLAGS += -DSNS_USE_TRANSFERPAK=0
#CFLAGS += -DSNS_USE_CONTROLLERPAK=0

N64_ROM_TITLE = "Stop 'N' Swop"
N64_TOOLFLAGS += --header ../ipl3/ipl3_dev.z64

src := stopnswop_example.c

assets_png  := $(wildcard assets/*.png)
assets_conv := $(addprefix filesystem/,$(notdir $(assets_png:%.png=%.sprite)))

MKSPRITE_FLAGS ?=

all: stopnswop_example_n64.z64

filesystem/%.sprite: assets/%.png
	@mkdir -p $(dir $@)
	@echo "    [SPRITE] $@"
	@$(N64_MKSPRITE) $(MKSPRITE_FLAGS) -f RGBA16 -o "$(dir $@)" "$<"

$(BUILD_DIR)/stopnswop_example_n64.dfs: $(assets_conv)
$(BUILD_DIR)/stopnswop_example_n64.elf: $(src:%.c=$(BUILD_DIR)/%.o) $(SNS_OBJS)
stopnswop_example_n64.z64: $(BUILD_DIR)/stopnswop_example_n64.dfs ../ipl3/ipl3_dev.z64

clean:
	rm -rf $(BUILD_DIR) filesystem stopnswop_example_n64.z64

-include $(wildcard $(BUILD_DIR)/*.d $(BUILD_DIR)/*/*.d)

.PHONY: all clean
