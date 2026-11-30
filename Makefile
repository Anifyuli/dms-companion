CC ?= cc
CXX ?= c++
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
CXXFLAGS ?= -O2 -std=c++11 -Wall -Wextra -Wpedantic
PREFIX ?= /usr
VERSION ?= 0.1.0

BUILD := build
BIN := $(BUILD)/dms-companion

GUI_BUILD := $(BUILD)/gui
GUI_BIN := $(BUILD)/dms-companion-gui
GUI_MOC := $(GUI_BUILD)/moc_companionbridge.cpp
GUI_QRC := $(GUI_BUILD)/qml.qrc.cpp
GUI_QML := gui/qml/Main.qml gui/qml/Strings.qml gui/qml/DuxTheme.qml gui/qml/DuxIcon.qml gui/qml/DuxButton.qml gui/qml/DuxWindowButton.qml gui/qml/DuxWindowControls.qml gui/qml/DuxField.qml gui/qml/DuxCombo.qml gui/qml/DuxSwitch.qml gui/qml/SettingsPane.qml gui/qml/SectionLabel.qml gui/qml/SettingsGroup.qml gui/qml/SettingRow.qml gui/qml/ValueLabel.qml gui/qml/PageTitle.qml gui/qml/ActionRow.qml gui/qml/DuxKeyCapture.qml gui/qml/DuxNumberStepper.qml gui/qml/NavSidebar.qml gui/qml/OverviewPage.qml gui/qml/ActionsPage.qml gui/qml/SplashPage.qml gui/qml/PanelPage.qml gui/qml/ShortcutsPage.qml gui/qml/InputsPage.qml gui/qml/LibreOfficePage.qml
GUI_ASSETS := gui/assets/dms-companion-gui-256.png gui/assets/dms-companion-gui-512.png gui/assets/dms-companion-gui.svg $(wildcard gui/assets/icons/*.svg)
MOC ?= moc-qt5
RCC ?= rcc-qt5
PKG_CONFIG ?= pkg-config
GUI_QT_MODULES ?= Qt5Core Qt5Gui Qt5Qml Qt5Quick
LOCAL_QT_PC ?= /tmp/opencode/qt5devel/usr/lib/pkgconfig
LOCAL_QT_LIB ?= /tmp/opencode/qt5devel/usr/lib
SYSTEM_GUI_QT_CFLAGS := $(shell PKG_CONFIG_PATH="$(PKG_CONFIG_PATH)" $(PKG_CONFIG) --cflags $(GUI_QT_MODULES) 2>/dev/null)
SYSTEM_GUI_QT_LIBS := $(shell PKG_CONFIG_PATH="$(PKG_CONFIG_PATH)" $(PKG_CONFIG) --libs $(GUI_QT_MODULES) 2>/dev/null)
ifneq ($(SYSTEM_GUI_QT_LIBS),)
# System Qt5 development packages win so RPM builds get a clean runpath.
GUI_PC_PATH := $(PKG_CONFIG_PATH)
GUI_QT_CFLAGS ?= $(SYSTEM_GUI_QT_CFLAGS)
GUI_QT_LIBS ?= $(SYSTEM_GUI_QT_LIBS)
else ifneq ($(wildcard $(LOCAL_QT_PC)/Qt5Qml.pc),)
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
	$(MOC) -o $@ $<

$(GUI_QRC): gui/qml.qrc $(GUI_QML) $(GUI_ASSETS)
	@mkdir -p $(GUI_BUILD)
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
	./tests/test_panel_cli.sh ./$(BIN)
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

clean:
	rm -rf $(BUILD) dms-companion-$(VERSION).tar.gz
