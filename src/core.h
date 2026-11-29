#ifndef DMS_COMPANION_CORE_H
#define DMS_COMPANION_CORE_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    DMS_MODE_NONE = 0,
    DMS_MODE_DARK,
    DMS_MODE_LIGHT
} DmsMode;

typedef struct {
    int idx;
    const char *output;
    bool focused;
} Workspace;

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
char *dms_libreoffice_patch_xcu_appearance(const char *xml, DmsMode mode);
bool dms_libreoffice_profile_current(const char *xml, DmsMode mode, const char *style);
bool dms_find_newest_state_file(const char *root, char *out, size_t len);

#endif
