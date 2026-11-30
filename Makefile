PS4_HOST ?= ps4
PS4_PORT ?= 9021

ifndef PS4_PAYLOAD_SDK
$(error PS4_PAYLOAD_SDK is undefined)
endif

include $(PS4_PAYLOAD_SDK)/toolchain/orbis.mk

ELF := NIMA1592_INFO.elf
CFLAGS := -Wall -Wextra -O2

.PHONY: all clean
all: $(ELF)

$(ELF): src/main.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(ELF) NIMA1592_INFO.bin
