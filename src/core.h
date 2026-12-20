#ifndef DMS_COMPANION_CORE_H
#define DMS_COMPANION_CORE_H

#include <stdbool.h>
#include <stddef.h>

#define DMS_PANEL_SELECTOR_LEN 32
#define DMS_PANEL_VALUE_LEN 128

typedef enum {
    DMS_MODE_NONE = 0,
    DMS_MODE_DARK,
    DMS_MODE_LIGHT
} DmsMode;

typedef struct {
    int idx;
    const char *output;
    bool focused;
    // Optional switch identifier for compositors whose workspaces are named
    // (hyprland, sway/i3). NULL means "switch by idx" (niri, mango tags).
    const char *name;
} Workspace;

typedef enum {
    DMS_LO_WINDOW_COLOR,
    DMS_LO_WINDOW_TEXT_COLOR,
    DMS_LO_BASE_COLOR,
    DMS_LO_BUTTON_COLOR,
    DMS_LO_BUTTON_TEXT_COLOR,
    DMS_LO_ACCENT_COLOR,
    DMS_LO_DISABLED_COLOR,
    DMS_LO_DISABLED_TEXT_COLOR,
    DMS_LO_SHADE_COLOR,
    DMS_LO_SEPARATOR_COLOR,
    DMS_LO_FACE_COLOR,
    DMS_LO_ACTIVE_COLOR,
    DMS_LO_ACTIVE_TEXT_COLOR,
    DMS_LO_ACTIVE_BORDER_COLOR,
    DMS_LO_FIELD_COLOR,
    DMS_LO_MENU_BAR_COLOR,
    DMS_LO_MENU_BAR_TEXT_COLOR,
    DMS_LO_MENU_BAR_HIGHLIGHT_COLOR,
    DMS_LO_MENU_BAR_HIGHLIGHT_TEXT_COLOR,
    DMS_LO_MENU_COLOR,
    DMS_LO_MENU_TEXT_COLOR,
    DMS_LO_MENU_HIGHLIGHT_COLOR,
    DMS_LO_MENU_HIGHLIGHT_TEXT_COLOR,
    DMS_LO_MENU_BORDER_COLOR,
    DMS_LO_INACTIVE_COLOR,
    DMS_LO_INACTIVE_TEXT_COLOR,
    DMS_LO_INACTIVE_BORDER_COLOR,
    DMS_LO_DOC_COLOR,
    DMS_LO_APP_BACKGROUND,
    DMS_LO_FONT_COLOR,
    DMS_LO_DOC_BOUNDARIES,
    DMS_LO_TABLE_BOUNDARIES,
    DMS_LO_LINKS,
    DMS_LO_LINKS_VISITED,
    DMS_LO_COLOR_COUNT
} DmsPaletteColor;

typedef struct {
    unsigned int color[DMS_LO_COLOR_COUNT];
} DmsPalette;

void dms_parse_value(const char *text, char *out, size_t len);
DmsMode dms_parse_color_scheme(const char *line);
const char *dms_mode_name(DmsMode mode);

size_t dms_select_workspaces(const Workspace *all, size_t count, const char *output,
                             Workspace *selected, size_t capacity);
bool dms_workspace_target(const Workspace *list, size_t count, const char *direction,
                          int *target);

char *dms_next_app(char **cursor);
bool dms_should_apply(const char *cached, DmsMode mode, const char *theme, bool force);
char *dms_libreoffice_family(const char *family);
char *dms_libreoffice_config_family(const char *text);
bool dms_libreoffice_style_available(const char *style,
                                     const char *const *available, size_t count);
char *dms_libreoffice_symbol_style(DmsMode mode, const char *family,
                                   const char *const *available, size_t count);
char *dms_libreoffice_patch_xcu(const char *xml, const char *style);
void dms_palette_from_text(const char *text, DmsMode mode, DmsPalette *palette);
unsigned int dms_palette_fingerprint(const DmsPalette *palette);
void dms_papirus_shades(const DmsPalette *palette, unsigned int *body,
                        unsigned int *edge, unsigned int *glyph);
char *dms_libreoffice_patch_xcu_appearance(const char *xml, DmsMode mode,
                                           const DmsPalette *palette);
bool dms_libreoffice_profile_current(const char *xml, DmsMode mode, const char *style,
                                     const DmsPalette *palette);
bool dms_find_newest_state_file(const char *root, char *out, size_t len);

typedef struct {
    bool autohide;
    bool fullscreen_only;
    int reveal_delay;
    char selector[DMS_PANEL_SELECTOR_LEN];
    char value[DMS_PANEL_VALUE_LEN];
} DmsPanelConfig;

bool dms_parse_bool(const char *text, bool fallback);
bool dms_parse_panel_config(const char *text, DmsPanelConfig *config);

#endif
