CC ?= cc
CXX ?= c++
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -Wpedantic
PREFIX ?= /usr
VERSION ?= 0.8.4

BUILD := build
BIN := $(BUILD)/dms-companion

GUI_BUILD := $(BUILD)/gui
GUI_BIN := $(BUILD)/dms-companion-gui
GUI_MOC := $(GUI_BUILD)/moc_companionbridge.cpp
GUI_QRC := $(GUI_BUILD)/qml.qrc.cpp
GUI_QML := $(wildcard gui/qml/*.qml)
GUI_ASSETS := gui/assets/dms-companion-gui-256.png gui/assets/dms-companion-gui-512.png gui/assets/dms-companion-gui.svg $(wildcard gui/assets/icons/*.svg) $(wildcard gui/assets/flags/*.svg)
QT6_LIBEXECS := $(shell qtpaths6 --qt-query QT_HOST_LIBEXECS 2>/dev/null || qmake6 -query QT_HOST_LIBEXECS 2>/dev/null || qmake-qt6 -query QT_HOST_LIBEXECS 2>/dev/null)
QT6_CORE_LIBEXECDIR := $(shell $(PKG_CONFIG) --variable=libexecdir Qt6Core 2>/dev/null)
MOC ?= $(shell command -v moc-qt6 moc 2>/dev/null | head -n1)
RCC ?= $(shell command -v rcc-qt6 rcc 2>/dev/null | head -n1)
ifeq ($(strip $(MOC)),)
MOC := $(firstword $(wildcard $(QT6_LIBEXECS)/moc $(QT6_CORE_LIBEXECDIR)/moc /usr/lib64/qt6/libexec/moc /usr/lib/qt6/libexec/moc /usr/lib64/qt6/bin/moc /usr/lib/qt6/bin/moc /usr/libexec/qt6/moc /usr/lib/*/qt6/libexec/moc /usr/lib/*/qt6/bin/moc /usr/bin/moc-qt6 /usr/bin/moc))
endif
ifeq ($(strip $(RCC)),)
RCC := $(firstword $(wildcard $(QT6_LIBEXECS)/rcc $(QT6_CORE_LIBEXECDIR)/rcc /usr/lib64/qt6/libexec/rcc /usr/lib/qt6/libexec/rcc /usr/lib64/qt6/bin/rcc /usr/lib/qt6/bin/rcc /usr/libexec/qt6/rcc /usr/lib/*/qt6/libexec/rcc /usr/lib/*/qt6/bin/rcc /usr/bin/rcc-qt6 /usr/bin/rcc))
endif
PKG_CONFIG ?= pkg-config
GUI_QT_MODULES ?= Qt6Core Qt6Gui Qt6Qml Qt6Quick Qt6Network
LOCAL_QT_PC ?=
LOCAL_QT_LIB ?=
SYSTEM_GUI_QT_CFLAGS := $(shell PKG_CONFIG_PATH="$(PKG_CONFIG_PATH)" $(PKG_CONFIG) --cflags $(GUI_QT_MODULES) 2>/dev/null)
SYSTEM_GUI_QT_LIBS := $(shell PKG_CONFIG_PATH="$(PKG_CONFIG_PATH)" $(PKG_CONFIG) --libs $(GUI_QT_MODULES) 2>/dev/null)
ifneq ($(SYSTEM_GUI_QT_LIBS),)
# System Qt6 development packages win so RPM builds get a clean runpath.
GUI_PC_PATH := $(PKG_CONFIG_PATH)
GUI_QT_CFLAGS ?= $(SYSTEM_GUI_QT_CFLAGS)
GUI_QT_LIBS ?= $(SYSTEM_GUI_QT_LIBS)
else ifneq ($(wildcard $(LOCAL_QT_PC)/Qt6Qml.pc),)
GUI_PC_PATH := $(LOCAL_QT_PC)$(if $(PKG_CONFIG_PATH),:$(PKG_CONFIG_PATH))
GUI_QT_LDFLAGS ?= -L$(LOCAL_QT_LIB) -Wl,-rpath,$(LOCAL_QT_LIB)
GUI_QT_CFLAGS ?= $(shell PKG_CONFIG_PATH="$(GUI_PC_PATH)" $(PKG_CONFIG) --cflags $(GUI_QT_MODULES) 2>/dev/null)
GUI_QT_LIBS ?= $(shell PKG_CONFIG_PATH="$(GUI_PC_PATH)" $(PKG_CONFIG) --libs $(GUI_QT_MODULES) 2>/dev/null)
else
GUI_PC_PATH := $(PKG_CONFIG_PATH)
GUI_QT_CFLAGS ?= $(SYSTEM_GUI_QT_CFLAGS)
GUI_QT_LIBS ?= $(SYSTEM_GUI_QT_LIBS)
endif

DESKTOP_DIR ?= $(PREFIX)/share/applications
ICON_256_DIR ?= $(PREFIX)/share/icons/hicolor/256x256/apps
ICON_512_DIR ?= $(PREFIX)/share/icons/hicolor/512x512/apps
ICON_SCALABLE_DIR ?= $(PREFIX)/share/icons/hicolor/scalable/apps
SPLASH_DIR ?= $(PREFIX)/share/dms-companion/splash
USER_UNIT_DIR ?= $(PREFIX)/lib/systemd/user
DMS_SPLASH_HOST ?= !*
SPLASH_UNIT := $(BUILD)/systemd/dms-splash.service

BASH_COMPLETION_DIR ?= $(PREFIX)/share/bash-completion/completions
ZSH_COMPLETION_DIR ?= $(PREFIX)/share/zsh/site-functions
FISH_COMPLETION_DIR ?= $(PREFIX)/share/fish/vendor_completions.d

.PHONY: all gui test test-core test-cli test-gui clean install install-gui install-splash dist

all: $(BIN)

gui: $(GUI_BIN)

$(GUI_MOC): gui/companionbridge.h
	@mkdir -p $(GUI_BUILD)
	@test -n "$(strip $(MOC))" || { echo "moc not found (install Qt6 tools / set MOC=...)" >&2; exit 1; }
	$(MOC) -o $@ $<

$(GUI_QRC): gui/qml.qrc $(GUI_QML) $(GUI_ASSETS)
	@mkdir -p $(GUI_BUILD)
	@test -n "$(strip $(RCC))" || { echo "rcc not found (install Qt6 tools / set RCC=...)" >&2; exit 1; }
	$(RCC) -o $@ $<

$(GUI_BIN): gui/main.cpp gui/companionbridge.cpp gui/companionbridge.h $(GUI_MOC) $(GUI_QRC)
	@mkdir -p $(GUI_BUILD)
	$(CXX) $(CXXFLAGS) $(GUI_QT_CFLAGS) -Igui -o $@ gui/main.cpp gui/companionbridge.cpp $(GUI_MOC) $(GUI_QRC) $(GUI_QT_LDFLAGS) $(GUI_QT_LIBS)

test-gui: $(GUI_BIN)
	QT_QPA_PLATFORM=offscreen QT_QUICK_CONTROLS_STYLE=Material ./$(GUI_BIN) --smoke
	./tests/test_gui_status_keys.sh
	./tests/test_gui_forms.sh

$(BIN): src/main.c src/core.c src/core.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Isrc -o $@ src/main.c src/core.c -lm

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
	./tests/test_greeter_cli.sh ./$(BIN)
	./tests/test_papirus_cli.sh ./$(BIN)
	./tests/test_panel_cli.sh ./$(BIN)
	./tests/test_shell_cli.sh ./$(BIN)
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
	install -Dm644 systemd/dms-companion-papirus-icons.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-papirus-icons.service
	install -Dm644 systemd/dms-companion-greeter.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/user/dms-companion-greeter.service
	install -Dm644 systemd/dms-companion-bluetooth-early.service \
		$(DESTDIR)$(PREFIX)/lib/systemd/system/dms-companion-bluetooth-early.service
	install -Dm644 systemd/system-preset/50-dms-companion.preset \
		$(DESTDIR)$(PREFIX)/lib/systemd/system-preset/50-dms-companion.preset
	install -Dm644 man/dms-companion.1 \
		$(DESTDIR)$(PREFIX)/share/man/man1/dms-companion.1
	@for p in shell/*.patch; do \
		install -Dm644 "$$p" "$(DESTDIR)$(PREFIX)/share/dms-companion/$$p"; \
	done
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

install-gui: $(GUI_BIN)
	install -Dm755 $(GUI_BIN) $(DESTDIR)$(PREFIX)/bin/dms-companion-gui
	install -Dm644 gui/dms-companion-gui.desktop \
		$(DESTDIR)$(DESKTOP_DIR)/dms-companion-gui.desktop
	install -Dm644 gui/assets/dms-companion-gui-256.png \
		$(DESTDIR)$(ICON_256_DIR)/dms-companion-gui.png
	install -Dm644 gui/assets/dms-companion-gui-512.png \
		$(DESTDIR)$(ICON_512_DIR)/dms-companion-gui.png
	install -Dm644 gui/assets/dms-companion-gui.svg \
		$(DESTDIR)$(ICON_SCALABLE_DIR)/dms-companion-gui.svg
	install -Dm644 gui/assets/ICON-NOTICE.md \
		$(DESTDIR)$(PREFIX)/share/licenses/dms-companion-gui/ICON-NOTICE.md
	install -Dm644 gui/assets/licenses/MATERIAL-LICENSE.txt \
		$(DESTDIR)$(PREFIX)/share/licenses/dms-companion-gui/MATERIAL-LICENSE.txt
	install -Dm644 gui/assets/licenses/PAPIRUS-LICENSE.txt \
		$(DESTDIR)$(PREFIX)/share/licenses/dms-companion-gui/PAPIRUS-LICENSE.txt
	install -Dm644 gui/assets/licenses/DASHBOARD-LICENSE.txt \
		$(DESTDIR)$(PREFIX)/share/licenses/dms-companion-gui/DASHBOARD-LICENSE.txt
	install -Dm644 gui/assets/licenses/SIMPLEICONS-KITTY-LICENSE.txt \
		$(DESTDIR)$(PREFIX)/share/licenses/dms-companion-gui/SIMPLEICONS-KITTY-LICENSE.txt

install-splash:
	@mkdir -p $(BUILD)/systemd
	awk -v host='$(DMS_SPLASH_HOST)' 'BEGIN { marker = "@DMS_SPLASH_HOST@" } { out = ""; rest = $$0; while ((i = index(rest, marker)) > 0) { out = out substr(rest, 1, i - 1) host; rest = substr(rest, i + length(marker)) } print out rest }' systemd/dms-splash.service.in > $(SPLASH_UNIT)
	install -Dm644 gui/splash/shell.qml $(DESTDIR)$(SPLASH_DIR)/shell.qml
	install -Dm644 $(SPLASH_UNIT) \
		$(DESTDIR)$(USER_UNIT_DIR)/dms-splash.service

dist:
	git archive --prefix=dms-companion-$(VERSION)/ -o dms-companion-$(VERSION).tar.gz HEAD

release:
	@test -n "$(RELEASE_VERSION)" || { \
		echo "usage: make release RELEASE_VERSION=x.y.z" >&2; exit 1; }
	@echo "$(VERSION) -> $(RELEASE_VERSION)"
	sed -i 's/^VERSION ?= .*/VERSION ?= $(RELEASE_VERSION)/' Makefile
	git add Makefile
	git commit -m "chore(release): $(RELEASE_VERSION)"
	git tag "v$(RELEASE_VERSION)"
	git push origin main "v$(RELEASE_VERSION)"
	@echo "released v$(RELEASE_VERSION); Copr webhook will build $(RELEASE_VERSION)-1"

clean:
	rm -rf $(BUILD) dms-companion-$(VERSION).tar.gz
