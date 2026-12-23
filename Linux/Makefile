ROOT := $(abspath ..)
BUILD := $(ROOT)/build
ENGINE := $(ROOT)/EngineRust
ENGINE_LIB := $(ENGINE)/target/release/libkeykey_engine.a
INCLUDES := -I$(ROOT)/include -I$(ROOT)/Linux/include
CFLAGS := -O2 -g -Wall -Wextra -std=c11 -D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L $(INCLUDES)
GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS := $(shell pkg-config --libs gtk+-3.0)
IBUS_CFLAGS := $(shell pkg-config --cflags ibus-1.0)
IBUS_LIBS := $(shell pkg-config --libs ibus-1.0)
ICU_CFLAGS := $(shell pkg-config --cflags icu-uc icu-i18n)
NATIVE_LIBS := -lsqlite3 -licuuc -licui18n -licudata -lm -ldl -lpthread

.PHONY: all engine clean

all: engine $(BUILD)/keykey-cli $(BUILD)/keykey-pad $(BUILD)/keykey-preferences $(BUILD)/keykey-setup $(BUILD)/ibus-engine-keykey

engine: $(ENGINE_LIB)

$(ENGINE_LIB):
	cargo build --manifest-path $(ENGINE)/Cargo.toml --release --offline

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/linux_text.o: $(ENGINE)/src/linux_text.c | $(BUILD)
	$(CC) $(CFLAGS) $(ICU_CFLAGS) -fPIC -c $< -o $@

$(BUILD)/kk_core.o: src/kk_core.c include/keykey_linux.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/keykey-cli: src/keykey_cli.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) src/keykey_cli.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) -o $@

$(BUILD)/keykey-pad: src/keykey_pad.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) src/keykey_pad.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(GTK_LIBS) -o $@

$(BUILD)/keykey-preferences: src/keykey_prefs.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) src/keykey_prefs.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(GTK_LIBS) -o $@

$(BUILD)/keykey-setup: src/keykey_setup.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) src/keykey_setup.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(GTK_LIBS) -o $@

$(BUILD)/ibus-engine-keykey: src/ibus_engine.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(IBUS_CFLAGS) src/ibus_engine.c $(BUILD)/kk_core.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(IBUS_LIBS) -o $@

clean:
	rm -rf $(BUILD)
