CC := clang
CFLAGS := -O2 -Wall -arch arm64 -Ivendor/iss -Ivendor/iss/include
FRAMEWORKS := -framework ApplicationServices -framework CoreFoundation -framework CoreGraphics
SRCS := src/main.c vendor/iss/ISS.c vendor/iss/event_serialize.c
BIN := build/instant-spaces
IDENTITY ?= Developer ID Application: Mert Duzgun (3HGP3W3TLD)

.PHONY: build sign install uninstall clean

build: $(BIN)

$(BIN): $(SRCS) vendor/iss/include/ISS.h vendor/iss/event_serialize.h
	mkdir -p build
	$(CC) $(CFLAGS) $(SRCS) $(FRAMEWORKS) -o $@

sign: $(BIN)
	codesign --force --options runtime --timestamp --identifier studio.vinena.instant-spaces --sign "$(IDENTITY)" $(BIN)
	codesign --verify --strict -v $(BIN)

install:
	scripts/install.sh

uninstall:
	scripts/uninstall.sh

clean:
	rm -rf "$(CURDIR)/build"
