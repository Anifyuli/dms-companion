#define _POSIX_C_SOURCE 200809L

#include "core.h"

#include <ctype.h>
#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define PANEL_LINE_MAX 4096

void dms_parse_value(const char *text, char *out, size_t len)
{
    size_t n;

    if (!out || len == 0) {
        return;
    }
    out[0] = '\0';
    if (!text) {
        return;
    }

    const char *end = strpbrk(text, "\r\n");
    n = end ? (size_t)(end - text) : strlen(text);
    while (n && isspace((unsigned char)text[0])) {
        text++;
        n--;
    }
    while (n && isspace((unsigned char)text[n - 1])) {
        n--;
    }
    if (n >= 2 && text[0] == '"' && text[n - 1] == '"') {
        text++;
        n -= 2;
    }
    if (n >= len) {
        n = len - 1;
    }
    memcpy(out, text, n);
    out[n] = '\0';
}

DmsMode dms_parse_color_scheme(const char *line)
{
    if (!line || !strstr(line, "SettingChanged")) {
        return DMS_MODE_NONE;
    }
    if (!strstr(line, "'org.gnome.desktop.interface', 'color-scheme'")) {
        return DMS_MODE_NONE;
    }
    if (strstr(line, "prefer-dark")) {
        return DMS_MODE_DARK;
    }
    if (strstr(line, "prefer-light") || strstr(line, "'default'")) {
        return DMS_MODE_LIGHT;
    }
    return DMS_MODE_NONE;
}

const char *dms_mode_name(DmsMode mode)
{
    if (mode == DMS_MODE_LIGHT) {
        return "light";
    }
    if (mode == DMS_MODE_DARK) {
        return "dark";
    }
    return "";
}

static int compare_workspaces(const void *a, const void *b)
{
    const Workspace *left = a;
    const Workspace *right = b;

    if (left->idx < right->idx) {
        return -1;
    }
    return left->idx > right->idx;
}

size_t dms_select_workspaces(const Workspace *all, size_t count, const char *output,
                             Workspace *selected, size_t capacity)
{
    size_t total = 0;

    if (!all || !output || !selected) {
        return 0;
    }
    for (size_t i = 0; i < count && total < capacity; i++) {
        if (all[i].output && strcmp(all[i].output, output) == 0) {
            selected[total++] = all[i];
        }
    }
    qsort(selected, total, sizeof(*selected), compare_workspaces);
    return total;
}

bool dms_workspace_target(const Workspace *list, size_t count, const char *direction,
                          int *target)
{
    size_t focused = count;

    if (!list || !target || count < 2 || !direction) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        if (list[i].focused) {
            focused = i;
            break;
        }
    }
    if (focused == count) {
        *target = list[0].idx;
        return true;
    }
    if (strcmp(direction, "next") == 0) {
        *target = focused == count - 1 ? list[0].idx : list[focused + 1].idx;
        return true;
    }
    if (strcmp(direction, "prev") == 0) {
        *target = focused == 0 ? list[count - 1].idx : list[focused - 1].idx;
        return true;
    }
    return false;
}

char *dms_next_app(char **cursor)
{
    if (!cursor || !*cursor) {
        return NULL;
    }

    while (**cursor) {
        char *line = *cursor;
        char *end = strpbrk(line, "\r\n");
        char *tail;

        if (end) {
            *end = '\0';
            *cursor = end + 1;
        } else {
            *cursor = line + strlen(line);
        }
        while (*line == ' ' || *line == '\t') {
            line++;
        }
        tail = line + strlen(line);
        while (tail > line && (tail[-1] == ' ' || tail[-1] == '\t' || tail[-1] == '\r')) {
            *--tail = '\0';
        }
        if (*line) {
            return line;
        }
    }
    return NULL;
}

bool dms_should_apply(const char *cached, DmsMode mode, const char *theme, bool force)
{
    char expected[512];

    if (force) {
        return true;
    }
    snprintf(expected, sizeof(expected), "%s:%s", dms_mode_name(mode), theme ? theme : "");
    return strcmp(cached ? cached : "", expected) != 0;
}

static const char *dms_find_before(const char *start, const char *end, const char *needle)
{
    const char *found = strstr(start, needle);

    return found && found < end ? found : NULL;
}

static const char *dms_find_last_before(const char *start, const char *end, const char *needle)
{
    const char *last = NULL;
    const char *cursor = start;
    size_t len = strlen(needle);

    while ((cursor = dms_find_before(cursor, end, needle)) != NULL) {
        last = cursor;
        cursor += len;
    }
    return last;
}

static char *dms_replace_range(const char *xml, const char *start, const char *end,
                               const char *replacement)
{
    size_t prefix = (size_t)(start - xml);
    size_t kept = strlen(xml) - (size_t)(end - start);
    char *result = malloc(prefix + kept + strlen(replacement) + 1);

    if (!result) {
        return NULL;
    }
    memcpy(result, xml, prefix);
    strcpy(result + prefix, replacement);
    strcat(result, end);
    return result;
}

static bool dms_safe_style(const char *style)
{
    const unsigned char *cursor;

    if (!style || !*style || strlen(style) >= 256) {
        return false;
    }
    for (cursor = (const unsigned char *)style; *cursor; cursor++) {
        if (*cursor < 0x20 || *cursor == 0x7f) {
            return false;
        }
    }
    return true;
}

static char *dms_xml_escape(const char *value)
{
    size_t len = strlen(value);
    char *escaped = malloc(len * 6 + 1);
    size_t out = 0;

    if (!escaped) {
        return NULL;
    }
    for (size_t i = 0; i < len; i++) {
        switch (value[i]) {
        case '&':
            memcpy(escaped + out, "&amp;", 5);
            out += 5;
            break;
        case '<':
            memcpy(escaped + out, "&lt;", 4);
            out += 4;
            break;
        case '>':
            memcpy(escaped + out, "&gt;", 4);
            out += 4;
            break;
        case '"':
            memcpy(escaped + out, "&quot;", 6);
            out += 6;
            break;
        case '\'':
            memcpy(escaped + out, "&apos;", 6);
            out += 6;
            break;
        default:
            escaped[out++] = value[i];
            break;
        }
    }
    escaped[out] = '\0';
    return escaped;
}

#define LIBREOFFICE_DEFAULT_FAMILY "papirus"

static char *libreoffice_normalize_family(const char *family)
{
    const char *start = family;
    const char *end;
    char *normalized;
    size_t len;

    if (!start) {
        return strdup(LIBREOFFICE_DEFAULT_FAMILY);
    }
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    end = start + strlen(start);
    while (end > start && isspace((unsigned char)end[-1])) {
        end--;
    }
    if (end == start) {
        return strdup(LIBREOFFICE_DEFAULT_FAMILY);
    }
    len = (size_t)(end - start);
    normalized = malloc(len + 1);
    if (!normalized) {
        return NULL;
    }
    for (size_t i = 0; i < len; i++) {
        normalized[i] = (char)tolower((unsigned char)start[i]);
    }
    normalized[len] = '\0';
    return normalized;
}

char *dms_libreoffice_family(const char *family)
{
    return libreoffice_normalize_family(family);
}

char *dms_libreoffice_config_family(const char *text)
{
    const char *line = text;

    if (!text) {
        return strdup(LIBREOFFICE_DEFAULT_FAMILY);
    }
    while (*line) {
        const char *end = strpbrk(line, "\r\n");
        const char *cursor = line;
        const char *key = "family";
        size_t key_len = strlen(key);

        end = end ? end : line + strlen(line);
        while (cursor < end && isspace((unsigned char)*cursor)) {
            cursor++;
        }
        if ((size_t)(end - cursor) >= key_len + 1 &&
            strncmp(cursor, key, key_len) == 0) {
            cursor += key_len;
            while (cursor < end && isspace((unsigned char)*cursor)) {
                cursor++;
            }
            if (cursor < end && *cursor == '=') {
                char value[256];

                cursor++;
                while (cursor < end && isspace((unsigned char)*cursor)) {
                    cursor++;
                }
                while (end > cursor && isspace((unsigned char)end[-1])) {
                    end--;
                }
                if (end > cursor && *cursor != '#') {
                    size_t len = (size_t)(end - cursor);

                    if (len >= sizeof(value)) {
                        len = sizeof(value) - 1;
                    }
                    memcpy(value, cursor, len);
                    value[len] = '\0';
                    return libreoffice_normalize_family(value);
                }
            }
        }
        if (!strpbrk(line, "\r\n")) {
            break;
        }
        line = strpbrk(line, "\r\n") + 1;
    }
    return strdup(LIBREOFFICE_DEFAULT_FAMILY);
}

bool dms_libreoffice_style_available(const char *style,
                                     const char *const *available, size_t count)
{
    if (!style || !*style || !available) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        if (available[i] && strcmp(style, available[i]) == 0) {
            return true;
        }
    }
    return false;
}

static bool libreoffice_has_dark_component(const char *style)
{
    const char *dark = strstr(style, "_dark");

    while (dark) {
        if (dark[5] == '\0' || dark[5] == '_') {
            return true;
        }
        dark = strstr(dark + 5, "_dark");
    }
    return false;
}

static char *libreoffice_dark_style(const char *family,
                                    const char *const *available, size_t count)
{
    char *candidate;
    size_t len;

    if (!family || !*family || libreoffice_has_dark_component(family)) {
        return strdup(family ? family : "");
    }
    len = strlen(family);
    if (len >= 4 && strcmp(family + len - 4, "_svg") == 0) {
        candidate = malloc(len - 4 + strlen("_dark_svg") + 1);
        if (!candidate) {
            return NULL;
        }
        memcpy(candidate, family, len - 4);
        strcpy(candidate + len - 4, "_dark_svg");
    } else {
        candidate = malloc(len + strlen("_dark") + 1);
        if (!candidate) {
            return NULL;
        }
        strcpy(candidate, family);
        strcat(candidate, "_dark");
    }
    if (!available || count == 0 ||
        dms_libreoffice_style_available(candidate, available, count)) {
        return candidate;
    }
    free(candidate);
    return strdup(family);
}

char *dms_libreoffice_symbol_style(DmsMode mode, const char *family,
                                   const char *const *available, size_t count)
{
    if (mode == DMS_MODE_NONE) {
        return strdup("");
    }
    if (mode == DMS_MODE_DARK) {
        return libreoffice_dark_style(family, available, count);
    }
    return strdup(family ? family : "");
}

static bool dms_libreoffice_item_prop(const char *xml, const char *path_at,
                                      const char *prop_name,
                                      const char **start, const char **end)
{
    const char *item_start = dms_find_last_before(xml, path_at, "<item");
    const char *item_end = strstr(path_at, "</item>");
    const char *cursor;

    if (!item_start || !item_end) {
        return false;
    }
    item_end += strlen("</item>");
    cursor = item_start;
    while ((cursor = dms_find_before(cursor, item_end, "<prop")) != NULL) {
        const char *head = strstr(cursor, ">");
        const char *name = strstr(cursor, prop_name);

        if (head && name && name < head && name < item_end) {
            const char *prop_end = strstr(cursor, "</prop>");

            if (prop_end && prop_end < item_end) {
                *start = cursor;
                *end = prop_end + strlen("</prop>");
                return true;
            }
        }
        cursor += strlen("<prop");
    }
    return false;
}

static char *dms_patch_xcu_prop(const char *xml, const char *path,
                                const char *prop_name, const char *value)
{
    char *escaped;
    char *prop = NULL;
    char *item = NULL;
    const char *limit;
    const char *path_at;
    const char *item_start;
    const char *item_end;
    const char *prop_start;
    const char *prop_end;
    char *result = NULL;
    bool replaced = false;

    if (!xml || !path || !prop_name || !dms_safe_style(value)) {
        return NULL;
    }
    escaped = dms_xml_escape(value);
    if (!escaped) {
        return NULL;
    }
    prop = malloc(strlen(prop_name) + strlen(escaped) + 64);
    if (!prop) {
        goto fail;
    }
    snprintf(prop, strlen(prop_name) + strlen(escaped) + 64,
             "<prop %s oor:op=\"fuse\"><value>%s</value></prop>", prop_name, escaped);
    item = malloc(strlen(path) + strlen(prop) + 64);
    if (!item) {
        goto fail;
    }
    snprintf(item, strlen(path) + strlen(prop) + 64, "<item %s>%s</item>\n", path, prop);

    result = malloc(strlen(xml) + 1);
    if (!result) {
        goto fail;
    }
    strcpy(result, xml);

    /* Replace every existing entry, including duplicates in later items. */
    limit = xml + strlen(xml);
    while ((path_at = dms_find_last_before(xml, limit, path)) != NULL) {
        item_start = dms_find_last_before(xml, path_at, "<item");
        if (dms_libreoffice_item_prop(xml, path_at, prop_name, &prop_start, &prop_end)) {
            char *next = dms_replace_range(result, result + (prop_start - xml),
                                           result + (prop_end - xml), prop);

            free(result);
            result = next;
            if (!next) {
                goto fail;
            }
            replaced = true;
            limit = item_start ? item_start : path_at;
        } else {
            limit = path_at;
        }
    }
    if (replaced) {
        goto done;
    }

    path_at = strstr(xml, path);
    if (path_at) {
        item_end = strstr(path_at, "</item>");
        if (item_end) {
            char *next = dms_replace_range(result, result + (item_end - xml),
                                           result + (item_end - xml), prop);

            free(result);
            result = next;
            if (!next) {
                goto fail;
            }
            goto done;
        }
    }

    item_end = strstr(xml, "</oor:items>");
    if (item_end) {
        char *next = dms_replace_range(result, result + (item_end - xml),
                                       result + (item_end - xml), item);

        free(result);
        result = next;
        if (!next) {
            goto fail;
        }
        goto done;
    }
    if (!*xml) {
        size_t len = strlen(item) + 160;
        char *fresh = malloc(len);

        if (!fresh) {
            goto fail;
        }
        snprintf(fresh, len,
                 "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                 "<oor:items xmlns:oor=\"http://openoffice.org/2001/registry\">\n"
                 "%s</oor:items>\n",
                 item);
        free(escaped);
        free(prop);
        free(item);
        free(result);
        return fresh;
    }

fail:
    free(result);
    result = NULL;
done:
    free(item);
    free(prop);
    free(escaped);
    return result;
}

char *dms_libreoffice_patch_xcu(const char *xml, const char *style)
{
    static const char *path = "oor:path=\"/org.openoffice.Office.Common/Misc\"";
    static const char *prop = "oor:name=\"SymbolStyle\"";

    if (!dms_safe_style(style)) {
        return NULL;
    }
    return dms_patch_xcu_prop(xml, path, prop, style);
}

static char *dms_patch_xcu_scheme_color(const char *xml, const char *scheme,
                                        const char *color, const char *prop_name,
                                        const char *value)
{
    char flat[512];
    char normalized[640];
    bool has_flat;
    bool has_normalized;
    char *result = NULL;

    snprintf(flat, sizeof(flat),
             "oor:path=\"/org.openoffice.Office.UI/ColorScheme/ColorSchemes/%s/%s\"",
             scheme, color);
    snprintf(normalized, sizeof(normalized),
             "oor:path=\"/org.openoffice.Office.UI/ColorScheme/ColorSchemes/"
             "org.openoffice.Office.UI:ColorScheme['%s']/%s\"",
             scheme, color);
    has_flat = strstr(xml, flat) != NULL;
    has_normalized = strstr(xml, normalized) != NULL;

    if (has_flat) {
        result = dms_patch_xcu_prop(xml, flat, prop_name, value);
        if (!result) {
            return NULL;
        }
    }
    if (has_normalized) {
        char *next = dms_patch_xcu_prop(result ? result : xml, normalized,
                                        prop_name, value);
        free(result);
        return next;
    }
    if (result) {
        return result;
    }
    return dms_patch_xcu_prop(xml, flat, prop_name, value);
}

struct LibreOfficeColor {
    const char *name;
    unsigned int dark;
    unsigned int light;
};

/*
 * Built-in light/dark schemes leave these colors unset, so LibreOffice falls
 * back to native GTK settings and can render a light UI while DMS is dark.
 * Explicit values make the requested mode independent of the desktop theme.
 * The paper stays white. In dark mode everything else, including the ruler and
 * the area behind the page, stays dark.
 */
static const struct LibreOfficeColor libreoffice_colors[] = {
    { "WindowColor", 0x32302f, 0xffffff },
    { "WindowTextColor", 0xddc7a1, 0x1b1b1b },
    { "BaseColor", 0x1b1b1b, 0xffffff },
    { "ButtonColor", 0x45403d, 0xf0f0f0 },
    { "ButtonTextColor", 0xddc7a1, 0x1b1b1b },
    { "AccentColor", 0x7daea3, 0x7daea3 },
    { "DisabledColor", 0x3c3836, 0xe0e0e0 },
    { "DisabledTextColor", 0x928374, 0x6c6c6c },
    { "ShadeColor", 0x1b1b1b, 0xd0d0d0 },
    { "SeparatorColor", 0x504945, 0xd0d0d0 },
    { "FaceColor", 0x45403d, 0xf0f0f0 },
    { "ActiveColor", 0x7daea3, 0x7daea3 },
    { "ActiveTextColor", 0x1b1b1b, 0x1b1b1b },
    { "ActiveBorderColor", 0x7daea3, 0x7daea3 },
    { "FieldColor", 0x1b1b1b, 0xffffff },
    { "MenuBarColor", 0x32302f, 0xf0f0f0 },
    { "MenuBarTextColor", 0xddc7a1, 0x1b1b1b },
    { "MenuBarHighlightColor", 0x7daea3, 0x7daea3 },
    { "MenuBarHighlightTextColor", 0x1b1b1b, 0x1b1b1b },
    { "MenuColor", 0x32302f, 0xffffff },
    { "MenuTextColor", 0xddc7a1, 0x1b1b1b },
    { "MenuHighlightColor", 0x7daea3, 0x7daea3 },
    { "MenuHighlightTextColor", 0x1b1b1b, 0x1b1b1b },
    { "MenuBorderColor", 0x504945, 0xd0d0d0 },
    { "InactiveColor", 0x32302f, 0xf0f0f0 },
    { "InactiveTextColor", 0x928374, 0x6c6c6c },
    { "InactiveBorderColor", 0x504945, 0xd0d0d0 },
    { "DocColor", 0xffffff, 0xffffff },
    { "AppBackground", 0x32302f, 0xffffff },
    { "FontColor", 0x1b1b1b, 0x1b1b1b },
    { "DocBoundaries", 0xc0c0c0, 0xc0c0c0 },
    { "TableBoundaries", 0xc0c0c0, 0xc0c0c0 },
    { "Links", 0x315069, 0x315069 },
    { "LinksVisited", 0x5a3a78, 0x5a3a78 },
    { NULL, 0, 0 }
};

char *dms_libreoffice_patch_xcu_appearance(const char *xml, DmsMode mode)
{
    static const char *appearance_path =
        "oor:path=\"/org.openoffice.Office.Common/Appearance\"";
    static const char *appearance_prop = "oor:name=\"ApplicationAppearance\"";
    static const char *scheme_path = "oor:path=\"/org.openoffice.Office.UI/ColorScheme\"";
    static const char *scheme_prop = "oor:name=\"CurrentColorScheme\"";
    const char *appearance;
    const char *scheme;
    const char *white_doc;
    char *patched;
    char *result;

    if (!xml || (mode != DMS_MODE_LIGHT && mode != DMS_MODE_DARK)) {
        return NULL;
    }
    appearance = mode == DMS_MODE_LIGHT ? "1" : "2";
    scheme = mode == DMS_MODE_LIGHT ? "COLOR_SCHEME_LIBREOFFICE_LIGHT"
                                    : "COLOR_SCHEME_LIBREOFFICE_DARK";
    white_doc = "true";
    patched = dms_patch_xcu_prop(xml, appearance_path, appearance_prop, appearance);
    if (!patched) {
        return NULL;
    }
    result = dms_patch_xcu_prop(patched, scheme_path, scheme_prop, scheme);
    free(patched);
    if (!result) {
        return NULL;
    }
    patched = result;
    result = dms_patch_xcu_prop(patched, appearance_path,
                                "oor:name=\"UseOnlyWhiteDocBackground\"", white_doc);
    free(patched);
    if (!result) {
        return NULL;
    }
    patched = result;
    result = dms_patch_xcu_prop(patched, appearance_path,
                                 "oor:name=\"LibreOfficeTheme\"", "1");
    free(patched);
    if (!result) {
        return NULL;
    }
    for (size_t i = 0; libreoffice_colors[i].name; i++) {
        char value[16];

        snprintf(value, sizeof(value), "%u", mode == DMS_MODE_LIGHT
                                            ? libreoffice_colors[i].light
                                            : libreoffice_colors[i].dark);
        static const char *const color_props[] = {
            "oor:name=\"Color\"",
            "oor:name=\"Light\"",
            "oor:name=\"Dark\""
        };

        for (size_t p = 0; p < sizeof(color_props) / sizeof(color_props[0]); p++) {
            patched = result;
            result = dms_patch_xcu_scheme_color(patched, scheme,
                                                libreoffice_colors[i].name,
                                                color_props[p], value);
            free(patched);
            if (!result) {
                return NULL;
            }
        }
    }
    return result;
}

bool dms_libreoffice_profile_current(const char *xml, DmsMode mode, const char *style)
{
    char *icon_patched;
    char *patched;
    bool current;

    if (!xml) {
        return false;
    }
    icon_patched = dms_libreoffice_patch_xcu(xml, style);
    if (!icon_patched) {
        return false;
    }
    patched = dms_libreoffice_patch_xcu_appearance(icon_patched, mode);
    free(icon_patched);
    if (!patched) {
        return false;
    }
    current = strcmp(patched, xml) == 0;
    free(patched);
    return current;
}

bool dms_find_newest_state_file(const char *root, char *out, size_t len)
{
    DIR *dir;
    struct dirent *entry;
    struct stat newest;
    bool found = false;

    if (!root || !out || len == 0) {
        return false;
    }
    dir = opendir(root);
    if (!dir) {
        return false;
    }

    while ((entry = readdir(dir))) {
        char path[PATH_MAX];
        struct stat info;
        const char *name = entry->d_name;

        if (name[0] == '.') {
            continue;
        }
        if (snprintf(path, sizeof(path), "%s/%s/.local/state/bluetooth/power", root, name) >=
            (int)sizeof(path)) {
            continue;
        }
        if (lstat(path, &info) != 0 || !S_ISREG(info.st_mode) || strlen(path) >= len) {
            continue;
        }
        if (!found || info.st_mtim.tv_sec > newest.st_mtim.tv_sec ||
            (info.st_mtim.tv_sec == newest.st_mtim.tv_sec &&
             info.st_mtim.tv_nsec > newest.st_mtim.tv_nsec)) {
            newest = info;
            snprintf(out, len, "%s", path);
            found = true;
        }
    }
    closedir(dir);
    return found;
}

bool dms_parse_bool(const char *text, bool fallback)
{
    if (!text || !*text) {
        return fallback;
    }
    if (strcasecmp(text, "true") == 0 || strcasecmp(text, "yes") == 0 ||
        strcmp(text, "1") == 0) {
        return true;
    }
    if (strcasecmp(text, "false") == 0 || strcasecmp(text, "no") == 0 ||
        strcmp(text, "0") == 0) {
        return false;
    }
    return fallback;
}

static bool dms_panel_token(const char *value, size_t max)
{
    size_t len;

    if (!value || !*value) {
        return false;
    }
    len = strlen(value);
    if (len >= max) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)value[i];

        if (!isalnum(c) && c != '_' && c != '.' && c != '-') {
            return false;
        }
    }
    return true;
}

bool dms_parse_panel_config(const char *text, DmsPanelConfig *config)
{
    char line[PANEL_LINE_MAX];
    const char *cursor = text ? text : "";
    bool valid = true;

    if (!config) {
        return false;
    }
    config->autohide = true;
    config->reveal_delay = 150;
    snprintf(config->selector, sizeof(config->selector), "%s", "index");
    snprintf(config->value, sizeof(config->value), "%s", "0");

    while (*cursor) {
        const char *end = strchr(cursor, '\n');
        const char *key;
        char *value;
        char *trimmed;
        size_t len;

        if (end) {
            len = (size_t)(end - cursor);
        } else {
            len = strlen(cursor);
        }
        if (len >= sizeof(line)) {
            len = sizeof(line) - 1;
        }
        memcpy(line, cursor, len);
        line[len] = '\0';
        cursor = end ? end + 1 : cursor + strlen(cursor);

        while (len && isspace((unsigned char)line[0])) {
            memmove(line, line + 1, --len);
            line[len] = '\0';
        }
        while (len && isspace((unsigned char)line[len - 1])) {
            line[--len] = '\0';
        }
        if (!len || line[0] == '#' || line[0] == '[') {
            continue;
        }

        key = line;
        value = strchr(line, '=');
        if (!value) {
            valid = false;
            continue;
        }
        *(char *)value = '\0';
        value++;
        while (*value && isspace((unsigned char)*value)) {
            value++;
        }
        trimmed = value + strlen(value);
        while (trimmed > value && isspace((unsigned char)trimmed[-1])) {
            *--trimmed = '\0';
        }

        if (strcmp(key, "autohide") == 0) {
            if (strcasecmp(value, "true") == 0 || strcasecmp(value, "yes") == 0 ||
                strcmp(value, "1") == 0) {
                config->autohide = true;
            } else if (strcasecmp(value, "false") == 0 || strcasecmp(value, "no") == 0 ||
                       strcmp(value, "0") == 0) {
                config->autohide = false;
            } else {
                valid = false;
            }
        } else if (strcmp(key, "reveal_delay") == 0) {
            char *endptr = NULL;
            long parsed = strtol(value, &endptr, 10);

            if (endptr == value || *endptr || parsed < 0 || parsed > 5000) {
                valid = false;
            } else {
                config->reveal_delay = (int)parsed;
            }
        } else if (strcmp(key, "selector") == 0) {
            if (strcmp(value, "id") != 0 && strcmp(value, "name") != 0 &&
                strcmp(value, "index") != 0) {
                valid = false;
            } else {
                snprintf(config->selector, sizeof(config->selector), "%s", value);
            }
        } else if (strcmp(key, "value") == 0) {
            if (!dms_panel_token(value, sizeof(config->value))) {
                valid = false;
            } else {
                snprintf(config->value, sizeof(config->value), "%s", value);
            }
        }
    }
    return valid;
}
