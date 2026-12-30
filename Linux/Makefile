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
GLIB_CFLAGS := $(shell pkg-config --cflags glib-2.0)
GLIB_LIBS := $(shell pkg-config --libs glib-2.0)
NATIVE_LIBS := -lsqlite3 $(GLIB_LIBS) -lm -ldl -lpthread

.PHONY: all engine locales clean

LOCALES := zh_HK zh_TW zh_CN

all: engine locales $(BUILD)/keykey-cli $(BUILD)/keykey-pad $(BUILD)/keykey-preferences $(BUILD)/keykey-setup $(BUILD)/ibus-engine-keykey

locales: $(BUILD)
	@command -v msgfmt >/dev/null || { echo "Missing msgfmt (gettext)" >&2; exit 1; }
	@for loc in $(LOCALES); do \
	  mkdir -p $(BUILD)/locale/$$loc/LC_MESSAGES; \
	  msgfmt -o $(BUILD)/locale/$$loc/LC_MESSAGES/keykey.mo $(ROOT)/Linux/po/$$loc.po; \
	done

engine: $(ENGINE_LIB)

$(ENGINE_LIB): $(ENGINE)/src/atomic_io.rs $(ENGINE)/src/ffi.rs $(ENGINE)/src/engine.rs $(ENGINE)/src/plist.rs $(ENGINE)/src/linux_ffi.rs $(ENGINE)/src/linux_text.c $(ENGINE)/build.rs $(ENGINE)/src/cantonese.rs $(ENGINE)/src/cin.rs $(ENGINE)/src/hkscs.rs $(ENGINE)/src/pinyin.rs $(ENGINE)/src/mandarin.rs $(ENGINE)/src/tc2sc.rs $(ENGINE)/src/user_db.rs $(ENGINE)/src/viterbi.rs $(ENGINE)/src/klm.rs $(ENGINE)/src/lib.rs
	cargo build --manifest-path $(ENGINE)/Cargo.toml --release --offline

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/linux_text.o: $(ENGINE)/src/linux_text.c | $(BUILD)
	$(CC) $(CFLAGS) $(GLIB_CFLAGS) -fPIC -c $< -o $@

$(BUILD)/kk_core.o: src/kk_core.c include/keykey_linux.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/custom_assoc.o: src/custom_assoc.c include/keykey_linux.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/keykey_ui.o: src/keykey_ui.c include/keykey_ui.h include/keykey_linux.h | $(BUILD)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -c $< -o $@

$(BUILD)/keykey-cli: src/keykey_cli.c $(BUILD)/kk_core.o $(BUILD)/custom_assoc.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) src/keykey_cli.c $(BUILD)/kk_core.o $(BUILD)/custom_assoc.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) -o $@

$(BUILD)/keykey-pad: src/keykey_pad.c $(BUILD)/kk_core.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) src/keykey_pad.c $(BUILD)/kk_core.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(GTK_LIBS) -o $@

$(BUILD)/keykey-preferences: src/keykey_prefs.c $(BUILD)/kk_core.o $(BUILD)/custom_assoc.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) src/keykey_prefs.c $(BUILD)/kk_core.o $(BUILD)/custom_assoc.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(GTK_LIBS) -o $@

$(BUILD)/keykey-setup: src/keykey_setup.c $(BUILD)/kk_core.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) src/keykey_setup.c $(BUILD)/kk_core.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(GTK_LIBS) -o $@

$(BUILD)/ibus-engine-keykey: src/ibus_engine.c $(BUILD)/kk_core.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) $(IBUS_CFLAGS) src/ibus_engine.c $(BUILD)/kk_core.o $(BUILD)/keykey_ui.o $(BUILD)/linux_text.o $(ENGINE_LIB) $(NATIVE_LIBS) $(GTK_LIBS) $(IBUS_LIBS) -lX11 -lXi -o $@

clean:
	rm -rf $(BUILD)
