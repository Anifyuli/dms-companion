CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
PREFIX ?= /usr
VERSION ?= 0.1.0

BUILD := build
BIN := $(BUILD)/dms-companion

BASH_COMPLETION_DIR ?= $(PREFIX)/share/bash-completion/completions
ZSH_COMPLETION_DIR ?= $(PREFIX)/share/zsh/site-functions
FISH_COMPLETION_DIR ?= $(PREFIX)/share/fish/vendor_completions.d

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
	./tests/test_libreoffice_cli.sh ./$(BIN)
	./tests/test_bluetooth_cli.sh ./$(BIN)
	./tests/test_bluetooth_root_fix.sh ./$(BIN)
	./tests/test_bluetooth_resume.sh ./$(BIN)
	./tests/test_bluetooth_reinit.sh ./$(BIN)
	./tests/test_kitty_cli.sh ./$(BIN)
	./tests/test_kvantum_cli.sh ./$(BIN)
	./tests/test_completions.sh

test: test-core test-cli

install: $(BIN)
	install -Dm755 $(BIN) $(DESTDIR)$(PREFIX)/bin/dms-companion
	install -Dm644 systemd/dms-companion-icons.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-icons.service
	install -Dm644 systemd/dms-companion-libreoffice-icons.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-libreoffice-icons.service
	install -Dm644 systemd/dms-companion-bluetooth.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-bluetooth.service
	install -Dm644 systemd/dms-companion-kitty.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-kitty.service
	install -Dm644 systemd/dms-companion-kvantum.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-kvantum.service
	install -Dm644 systemd/dms-companion-bluetooth-early.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/system/dms-companion-bluetooth-early.service
	install -Dm644 systemd/system-preset/50-dms-companion.preset \
		$(DESTDIR)$(PREFIX)/lib/systemd/system-preset/50-dms-companion.preset
	install -Dm644 man/dms-companion.1 \
		$(DESTDIR)$(PREFIX)/share/man/man1/dms-companion.1
	install -Dm644 completions/dms-companion.bash \
		$(DESTDIR)$(BASH_COMPLETION_DIR)/dms-companion
	install -Dm644 completions/_dms-companion \
		$(DESTDIR)$(ZSH_COMPLETION_DIR)/_dms-companion
	install -Dm644 completions/dms-companion.fish \
		$(DESTDIR)$(FISH_COMPLETION_DIR)/dms-companion.fish
	install -Dm644 README.md \
		$(DESTDIR)$(PREFIX)/share/doc/dms-companion/README.md
	install -Dm644 docs/en/USAGE.md \
		$(DESTDIR)$(PREFIX)/share/doc/dms-companion/en/USAGE.md
	install -Dm644 docs/id/PANDUAN.md \
		$(DESTDIR)$(PREFIX)/share/doc/dms-companion/id/PANDUAN.md
	install -Dm644 LICENSE \
		$(DESTDIR)$(PREFIX)/share/licenses/dms-companion/LICENSE

dist:
	git archive --prefix=dms-companion-$(VERSION)/ -o dms-companion-$(VERSION).tar.gz HEAD

clean:
	rm -rf $(BUILD) dms-companion-$(VERSION).tar.gz
