# Stop 'n' Swop for libdragon games. In your game's Makefile, after "include $(N64_INST)/include/n64.mk":

SNS_N64_DIR := $(SNS_DIR)/n64/stopnswop

CFLAGS += -I$(SNS_DIR)/n64 -I$(SNS_DIR)/common

# Reserves the RAM where IPL3 leaves the payload (SNS_ORIGIN in stopnswop_n64.h) so the game's code and variables can never be placed there. 
LDFLAGS += --section-start=.noinit.snsOriginReserved=0x801FFC00
LDFLAGS += --require-defined=snsOriginReserved

SNS_OBJS := $(addprefix $(BUILD_DIR)/stopnswop/,stopnswop.o stopnswop_transferpak.o stopnswop_controllerpak.o)

$(BUILD_DIR)/stopnswop/%.o: $(SNS_N64_DIR)/%.c
	@mkdir -p $(dir $@)
	@echo "    [CC] $<"
	$(CC) -c $(CFLAGS) -o $@ $<
