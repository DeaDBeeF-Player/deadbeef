# Builds the plugin with GNU make. See README.md.
#
#     make             build/localized_ui_plugin.so (.dylib on macOS, .dll on Windows)
#     make install     copy it to the plugin folder of the user
#     make dist        a zip archive to publish
#     make update-po   after a change of the texts: update po/*.po
#     make clean

NAME = localized_ui_plugin
VERSION = 1.0

# Change these when you copy the example out of the source tree of DeaDBeeF
DEADBEEF_INCLUDE ?= ../../include
TINYTEXT ?= ../../external/tinytext

CFLAGS ?= -O2 -Wall
ifeq ($(OS),Windows_NT)
    SYSTEM ?= Windows
else
    SYSTEM ?= $(shell uname -s)
endif

ifeq ($(SYSTEM),Darwin)
    EXT = dylib
    ARCH = universal
    # tinytext needs CoreFoundation, to ask the system for the languages of the user
    PLATFORM_FLAGS = -fPIC -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 -framework CoreFoundation
    PLUGIN_DIR ?= $(HOME)/Library/Application Support/Deadbeef/Plugins
else ifeq ($(SYSTEM),Windows)
    EXT = dll
    ARCH ?= $(shell uname -m)
    PLUGIN_DIR ?= $(USERPROFILE)/AppData/Roaming/deadbeef/plugins
else
    EXT = so
    ARCH ?= $(shell uname -m)
    PLATFORM_FLAGS = -fPIC
    PLUGIN_DIR ?= $(HOME)/.local/lib/deadbeef
endif

PLUGIN = build/$(NAME).$(EXT)
TRANSLATIONS = build/translations.c
SOURCES = $(NAME).c $(TRANSLATIONS) $(wildcard $(TINYTEXT)/src/*.c)
PO = $(wildcard po/*.po)
POT = build/$(NAME).pot

all: $(PLUGIN)

# TINYTEXT_STATIC hides the functions of tinytext in the plugin: the player has its own copy
$(PLUGIN): $(SOURCES)
	$(CC) -std=c99 $(CFLAGS) -shared -DTINYTEXT_STATIC -I$(DEADBEEF_INCLUDE) -I$(TINYTEXT)/src -o $@ $(SOURCES) \
	    $(PLATFORM_FLAGS) $(LDFLAGS)

# The translations of all languages as a C file. Needs Python 3, and msgfmt of gettext
$(TRANSLATIONS): $(PO) $(TINYTEXT)/tools/tinytext_table.py
	mkdir -p build
	python3 $(TINYTEXT)/tools/tinytext_table.py --name plugin_translations -o $@ $(PO)

install: $(PLUGIN)
	mkdir -p "$(PLUGIN_DIR)"
	cp $(PLUGIN) "$(PLUGIN_DIR)/"

dist: $(PLUGIN)
	rm -f build/$(NAME)-*.zip
	zip -j build/$(NAME)-$(VERSION)-$(SYSTEM)-$(ARCH).zip $(PLUGIN)

update-po:
	mkdir -p build
	xgettext --from-code=UTF-8 --keyword=_ --keyword=N_ --keyword=C_:1c,2 --keyword=P_:1,2 \
	    --add-comments=TRANSLATORS: --package-name=$(NAME) -o $(POT) $(NAME).c
	for po in $(PO); do msgmerge --update --backup=none $$po $(POT) || exit 1; done

clean:
	rm -rf build

.PHONY: all install dist update-po clean
