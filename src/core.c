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

static const unsigned int libreoffice_dark_defaults[DMS_LO_COLOR_COUNT] = {
    0x32302f, 0xddc7a1, 0x1b1b1b, 0x45403d, 0xddc7a1, 0x7daea3, 0x3c3836,
    0x928374, 0x1b1b1b, 0x504945, 0x45403d, 0x7daea3, 0x1b1b1b, 0x7daea3,
    0x1b1b1b, 0x32302f, 0xddc7a1, 0x7daea3, 0x1b1b1b, 0x32302f, 0xddc7a1,
    0x7daea3, 0x1b1b1b, 0x504945, 0x32302f, 0x928374, 0x504945, 0xffffff,
    0x32302f, 0x1b1b1b, 0xc0c0c0, 0xc0c0c0, 0x315069, 0x5a3a78
};

static const unsigned int libreoffice_light_defaults[DMS_LO_COLOR_COUNT] = {
    0xffffff, 0x1b1b1b, 0xffffff, 0xf0f0f0, 0x1b1b1b, 0x7daea3, 0xe0e0e0,
    0x6c6c6c, 0xd0d0d0, 0xd0d0d0, 0xf0f0f0, 0x7daea3, 0x1b1b1b, 0x7daea3,
    0xffffff, 0xf0f0f0, 0x1b1b1b, 0x7daea3, 0x1b1b1b, 0xffffff, 0x1b1b1b,
    0x7daea3, 0x1b1b1b, 0xd0d0d0, 0xf0f0f0, 0x6c6c6c, 0xd0d0d0, 0xffffff,
    0xffffff, 0x1b1b1b, 0xc0c0c0, 0xc0c0c0, 0x315069, 0x5a3a78
};

static char *dms_trim(char *text)
{
    char *end;

    while (*text && isspace((unsigned char)*text)) {
        text++;
    }
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) {
        *--end = '\0';
    }
    return text;
}

static bool dms_parse_rgb(const char *text, unsigned int *rgb)
{
    int red;
    int green;
    int blue;

    if (sscanf(text, "%d,%d,%d", &red, &green, &blue) != 3) {
        return false;
    }
    if (red < 0 || red > 255 || green < 0 || green > 255 || blue < 0 || blue > 255) {
        return false;
    }
    *rgb = ((unsigned int)red << 16) | ((unsigned int)green << 8) | (unsigned int)blue;
    return true;
}

static void dms_palette_set(DmsPalette *palette, DmsPaletteColor slot, unsigned int rgb)
{
    palette->color[slot] = rgb;
}

static void dms_apply_scheme_key(DmsPalette *palette, const char *section,
                                 const char *key, unsigned int rgb)
{
    if (strcmp(section, "[Colors:Window]") == 0) {
        if (strcmp(key, "BackgroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_WINDOW_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_APP_BACKGROUND, rgb);
        } else if (strcmp(key, "ForegroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_WINDOW_TEXT_COLOR, rgb);
        } else if (strcmp(key, "BackgroundAlternate") == 0) {
            dms_palette_set(palette, DMS_LO_SEPARATOR_COLOR, rgb);
        }
        return;
    }
    if (strcmp(section, "[Colors:View]") == 0) {
        if (strcmp(key, "BackgroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_BASE_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_FIELD_COLOR, rgb);
        } else if (strcmp(key, "BackgroundAlternate") == 0) {
            dms_palette_set(palette, DMS_LO_DISABLED_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_SHADE_COLOR, rgb);
        } else if (strcmp(key, "ForegroundInactive") == 0) {
            dms_palette_set(palette, DMS_LO_DISABLED_TEXT_COLOR, rgb);
        } else if (strcmp(key, "ForegroundLink") == 0) {
            dms_palette_set(palette, DMS_LO_LINKS, rgb);
        } else if (strcmp(key, "ForegroundVisited") == 0) {
            dms_palette_set(palette, DMS_LO_LINKS_VISITED, rgb);
        }
        return;
    }
    if (strcmp(section, "[Colors:Button]") == 0) {
        if (strcmp(key, "BackgroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_BUTTON_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_FACE_COLOR, rgb);
        } else if (strcmp(key, "ForegroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_BUTTON_TEXT_COLOR, rgb);
        }
        return;
    }
    if (strcmp(section, "[Colors:Selection]") == 0) {
        if (strcmp(key, "BackgroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_ACCENT_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_ACTIVE_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_MENU_HIGHLIGHT_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_MENU_BAR_HIGHLIGHT_COLOR, rgb);
        } else if (strcmp(key, "BackgroundAlternate") == 0) {
            dms_palette_set(palette, DMS_LO_ACTIVE_BORDER_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_MENU_BORDER_COLOR, rgb);
        } else if (strcmp(key, "ForegroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_ACTIVE_TEXT_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_MENU_HIGHLIGHT_TEXT_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_MENU_BAR_HIGHLIGHT_TEXT_COLOR, rgb);
        }
        return;
    }
    if (strcmp(section, "[Colors:Header]") == 0) {
        if (strcmp(key, "BackgroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_MENU_BAR_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_MENU_COLOR, rgb);
        } else if (strcmp(key, "ForegroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_MENU_BAR_TEXT_COLOR, rgb);
            dms_palette_set(palette, DMS_LO_MENU_TEXT_COLOR, rgb);
        } else if (strcmp(key, "BackgroundAlternate") == 0) {
            dms_palette_set(palette, DMS_LO_MENU_BORDER_COLOR, rgb);
        }
        return;
    }
    if (strcmp(section, "[Colors:Header][Inactive]") == 0) {
        if (strcmp(key, "BackgroundNormal") == 0) {
            dms_palette_set(palette, DMS_LO_INACTIVE_COLOR, rgb);
        } else if (strcmp(key, "ForegroundInactive") == 0) {
            dms_palette_set(palette, DMS_LO_INACTIVE_TEXT_COLOR, rgb);
        } else if (strcmp(key, "BackgroundAlternate") == 0) {
            dms_palette_set(palette, DMS_LO_INACTIVE_BORDER_COLOR, rgb);
        }
    }
}

void dms_palette_from_text(const char *text, DmsMode mode, DmsPalette *palette)
{
    char section[512] = "";
    const char *cursor;

    if (!palette) {
        return;
    }
    memcpy(palette->color, mode == DMS_MODE_LIGHT ? libreoffice_light_defaults
                                                  : libreoffice_dark_defaults,
           sizeof(palette->color));
    if (!text) {
        return;
    }

    cursor = text;
    while (*cursor) {
        const char *end = strchr(cursor, '\n');
        char line[512];
        size_t len = end ? (size_t)(end - cursor) : strlen(cursor);
        char *equals;
        unsigned int rgb;

        if (len >= sizeof(line)) {
            len = sizeof(line) - 1;
        }
        memcpy(line, cursor, len);
        line[len] = '\0';
        cursor = end ? end + 1 : cursor + strlen(cursor);
        dms_trim(line);
        if (!*line) {
            continue;
        }
        if (line[0] == '[') {
            snprintf(section, sizeof(section), "%s", line);
            continue;
        }
        equals = strchr(line, '=');
        if (!equals) {
            continue;
        }
        *equals = '\0';
        if (!dms_parse_rgb(dms_trim(equals + 1), &rgb)) {
            continue;
        }
        dms_apply_scheme_key(palette, section, dms_trim(line), rgb);
    }
}

unsigned int dms_palette_fingerprint(const DmsPalette *palette)
{
    unsigned int hash = 2166136261u;

    if (!palette) {
        return 0;
    }
    for (size_t i = 0; i < DMS_LO_COLOR_COUNT; i++) {
        for (size_t shift = 0; shift < 32; shift += 8) {
            hash ^= (palette->color[i] >> shift) & 0xffu;
            hash *= 16777619u;
        }
    }
    return hash;
}

static unsigned int dms_luma(unsigned int rgb)
{
    unsigned int red = (rgb >> 16) & 0xffu;
    unsigned int green = (rgb >> 8) & 0xffu;
    unsigned int blue = rgb & 0xffu;

    return 299u * red + 587u * green + 114u * blue;
}

void dms_papirus_shades(const DmsPalette *palette, unsigned int *body,
                        unsigned int *edge, unsigned int *glyph)
{
    unsigned int primary;
    unsigned int container;

    if (!palette || !body || !edge || !glyph) {
        return;
    }
    primary = palette->color[DMS_LO_ACCENT_COLOR];
    container = palette->color[DMS_LO_ACTIVE_BORDER_COLOR];
    if (dms_luma(primary) >= dms_luma(container)) {
        *body = primary;
        *edge = container;
    } else {
        *body = container;
        *edge = primary;
    }
    *glyph = palette->color[DMS_LO_ACTIVE_TEXT_COLOR];
}

static const char *const libreoffice_color_names[DMS_LO_COLOR_COUNT] = {
    "WindowColor", "WindowTextColor", "BaseColor", "ButtonColor",
    "ButtonTextColor", "AccentColor", "DisabledColor", "DisabledTextColor",
    "ShadeColor", "SeparatorColor", "FaceColor", "ActiveColor",
    "ActiveTextColor", "ActiveBorderColor", "FieldColor", "MenuBarColor",
    "MenuBarTextColor", "MenuBarHighlightColor", "MenuBarHighlightTextColor",
    "MenuColor", "MenuTextColor", "MenuHighlightColor",
    "MenuHighlightTextColor", "MenuBorderColor", "InactiveColor",
    "InactiveTextColor", "InactiveBorderColor", "DocColor", "AppBackground",
    "FontColor", "DocBoundaries", "TableBoundaries", "Links", "LinksVisited"
};

char *dms_libreoffice_patch_xcu_appearance(const char *xml, DmsMode mode,
                                           const DmsPalette *palette)
{
    static const char *appearance_path =
        "oor:path=\"/org.openoffice.Office.Common/Appearance\"";
    static const char *appearance_prop = "oor:name=\"ApplicationAppearance\"";
    static const char *scheme_path = "oor:path=\"/org.openoffice.Office.UI/ColorScheme\"";
    static const char *scheme_prop = "oor:name=\"CurrentColorScheme\"";
    static const char *const color_props[] = {
        "oor:name=\"Color\"",
        "oor:name=\"Light\"",
        "oor:name=\"Dark\""
    };
    DmsPalette fallback;
    const char *appearance;
    const char *scheme;
    char *patched;
    char *result;

    if (!xml || (mode != DMS_MODE_LIGHT && mode != DMS_MODE_DARK)) {
        return NULL;
    }
    if (!palette) {
        dms_palette_from_text(NULL, mode, &fallback);
        palette = &fallback;
    }
    appearance = mode == DMS_MODE_LIGHT ? "1" : "2";
    scheme = mode == DMS_MODE_LIGHT ? "COLOR_SCHEME_LIBREOFFICE_LIGHT"
                                    : "COLOR_SCHEME_LIBREOFFICE_DARK";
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
                                 "oor:name=\"UseOnlyWhiteDocBackground\"", "true");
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
    for (size_t i = 0; i < DMS_LO_COLOR_COUNT; i++) {
        char value[16];

        snprintf(value, sizeof(value), "%u", palette->color[i]);
        for (size_t p = 0; p < sizeof(color_props) / sizeof(color_props[0]); p++) {
            patched = result;
            result = dms_patch_xcu_scheme_color(patched, scheme,
                                                 libreoffice_color_names[i],
                                                 color_props[p], value);
            free(patched);
            if (!result) {
                return NULL;
            }
        }
    }
    return result;
}

bool dms_libreoffice_profile_current(const char *xml, DmsMode mode, const char *style,
                                     const DmsPalette *palette)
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
    patched = dms_libreoffice_patch_xcu_appearance(icon_patched, mode, palette);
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
    config->fullscreen_only = false;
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

        if (strcmp(key, "autohide") == 0 || strcmp(key, "fullscreen_only") == 0) {
            bool parsed = false;
            if (strcasecmp(value, "true") == 0 || strcasecmp(value, "yes") == 0 ||
                strcmp(value, "1") == 0) {
                parsed = true;
            } else if (strcasecmp(value, "false") == 0 || strcasecmp(value, "no") == 0 ||
                       strcmp(value, "0") == 0) {
                parsed = false;
            } else {
                valid = false;
                continue;
            }
            if (strcmp(key, "autohide") == 0) {
                config->autohide = parsed;
            } else {
                config->fullscreen_only = parsed;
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
