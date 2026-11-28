CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
PREFIX ?= /usr
VERSION ?= 0.1.0

BUILD := build
BIN := $(BUILD)/dms-companion

.PHONY: all test test-core test-cli clean install dist

all: $(BIN)

$(BIN): src/main.c src/core.c src/core.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Isrc -o $@ src/main.c src/core.c

$(BUILD)/test_core: tests/test_core.c src/core.c src/core.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Isrc -o $@ tests/test_core.c src/core.c

test-core: $(BUILD)/test_core
	./$(BUILD)/test_core

test-cli: $(BIN)
	./tests/test_cli.sh ./$(BIN)
	./tests/test_bluetooth_cli.sh ./$(BIN)

test: test-core test-cli

install: $(BIN)
	install -Dm755 $(BIN) $(DESTDIR)$(PREFIX)/bin/dms-companion
	install -Dm644 systemd/dms-companion-icons.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-icons.service
	install -Dm644 systemd/dms-companion-bluetooth.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-bluetooth.service

dist:
	git archive --prefix=dms-companion-$(VERSION)/ -o dms-companion-$(VERSION).tar.gz HEAD

clean:
	rm -rf $(BUILD) dms-companion-$(VERSION).tar.gz
