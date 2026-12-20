#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "core.h"

static int failures = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #cond);        \
            failures++;                                                        \
        }                                                                      \
    } while (0)

static size_t count_occurrences(const char *text, const char *needle)
{
    size_t count = 0;
    const char *cursor = text;

    if (!text || !needle || !*needle) {
        return 0;
    }
    while ((cursor = strstr(cursor, needle)) != NULL) {
        count++;
        cursor += strlen(needle);
    }
    return count;
}

static const char *const libreoffice_sample_scheme =
    "[Colors:Window]\n"
    "BackgroundNormal=1,2,3\n"
    "ForegroundNormal=4,5,6\n"
    "BackgroundAlternate=7,8,9\n"
    "[Colors:View]\n"
    "BackgroundNormal=10,11,12\n"
    "BackgroundAlternate=13,14,15\n"
    "ForegroundInactive=16,17,18\n"
    "ForegroundLink=19,20,21\n"
    "ForegroundVisited=22,23,24\n"
    "[Colors:Button]\n"
    "BackgroundNormal=25,26,27\n"
    "ForegroundNormal=28,29,30\n"
    "[Colors:Selection]\n"
    "BackgroundNormal=31,32,33\n"
    "ForegroundNormal=34,35,36\n"
    "[Colors:Header]\n"
    "BackgroundNormal=37,38,39\n"
    "ForegroundNormal=40,41,42\n"
    "[Colors:Header][Inactive]\n"
    "BackgroundNormal=43,44,45\n"
    "ForegroundInactive=46,47,48\n"
    "BackgroundAlternate=49,50,51\n";

static void test_parse_dms_value(void)
{
    char out[128];

    dms_parse_value("\"Papirus-Dark\"\r\n", out, sizeof(out));
    CHECK(strcmp(out, "Papirus-Dark") == 0);
    dms_parse_value("\"System Default\"\n", out, sizeof(out));
    CHECK(strcmp(out, "System Default") == 0);
    dms_parse_value("\n", out, sizeof(out));
    CHECK(strcmp(out, "") == 0);
}

static void test_color_scheme(void)
{
    const char *signal =
        "org.freedesktop.portal.Desktop.SettingChanged "
        "'org.gnome.desktop.interface', 'color-scheme', <'prefer-dark'>";

    CHECK(dms_parse_color_scheme(signal) == DMS_MODE_DARK);
    char line[256];
    snprintf(line, sizeof(line), "%s", signal);
    char *pos = strstr(line, "prefer-dark");
    memcpy(pos, "prefer-light", strlen("prefer-light"));
    CHECK(dms_parse_color_scheme(line) == DMS_MODE_LIGHT);
    CHECK(dms_parse_color_scheme("some other dbus signal") == DMS_MODE_NONE);
    CHECK(dms_parse_color_scheme("SettingChanged 'org.gnome.desktop.interface', 'icon-theme'") ==
          DMS_MODE_NONE);
}

static void test_workspaces(void)
{
    const char *hdmi = "HDMI-A-1";
    const char *edp = "eDP-1";
    Workspace all[] = {
        {3, hdmi, false, NULL}, {1, hdmi, true, NULL},
        {2, hdmi, false, NULL}, {9, edp, true, NULL}};
    Workspace selected[8];
    size_t count = dms_select_workspaces(all, 4, hdmi, selected, 8);
    int target = 0;

    CHECK(count == 3);
    CHECK(selected[0].idx == 1 && selected[1].idx == 2 && selected[2].idx == 3);
    CHECK(dms_workspace_target(selected, count, "next", &target) && target == 2);
    CHECK(dms_workspace_target(selected, count, "prev", &target) && target == 3);

    Workspace sparse[] = {{1, hdmi, false, NULL}, {4, hdmi, true, NULL},
                          {7, hdmi, false, NULL}};
    CHECK(dms_workspace_target(sparse, 3, "next", &target) && target == 7);
    CHECK(dms_workspace_target(sparse, 3, "prev", &target) && target == 1);

    Workspace one[] = {{1, hdmi, true, NULL}};
    CHECK(!dms_workspace_target(one, 1, "next", &target));
    CHECK(!dms_workspace_target(one, 1, "bogus", &target));

    Workspace unfocused[] = {{1, hdmi, false, NULL}, {2, hdmi, false, NULL}};
    CHECK(dms_workspace_target(unfocused, 2, "next", &target) && target == 1);
}

static void test_flatpak_apps(void)
{
    char text[] = "org.gnome.Builder\ncom.spotify.Client\n\n";
    char *cursor = text;
    char *app = dms_next_app(&cursor);

    CHECK(app && strcmp(app, "org.gnome.Builder") == 0);
    app = dms_next_app(&cursor);
    CHECK(app && strcmp(app, "com.spotify.Client") == 0);
    CHECK(dms_next_app(&cursor) == NULL);
}

static void test_should_apply(void)
{
    CHECK(!dms_should_apply("dark:Papirus-Dark", DMS_MODE_DARK, "Papirus-Dark", false));
    CHECK(dms_should_apply("dark:Papirus", DMS_MODE_DARK, "Papirus-Dark", false));
    CHECK(dms_should_apply("dark:Papirus-Dark", DMS_MODE_LIGHT, "Papirus-Light", false));
    CHECK(dms_should_apply("dark:Papirus-Dark", DMS_MODE_DARK, "Papirus-Dark", true));
}

static void check_family(const char *value, const char *expected)
{
    char *family = dms_libreoffice_family(value);

    CHECK(family != NULL);
    if (family) {
        CHECK(strcmp(family, expected) == 0);
        free(family);
    }
}

static void check_style(DmsMode mode, const char *family,
                        const char *const *available, size_t count,
                        const char *expected)
{
    char *style = dms_libreoffice_symbol_style(mode, family, available, count);

    CHECK(style != NULL);
    if (style) {
        CHECK(strcmp(style, expected) == 0);
        free(style);
    }
}

static void test_libreoffice_style(void)
{
    const char *available[] = {
        "breeze", "breeze_dark", "breeze_dark_svg", "breeze_svg",
        "colibre", "colibre_dark", "papirus", "papirus_dark",
        "sifr", "sifr_dark", "sukapura", "sukapura_dark", "yaru"};
    size_t count = sizeof(available) / sizeof(available[0]);

    check_family(NULL, "papirus");
    check_family("", "papirus");
    check_family("COLIBRE", "colibre");
    check_family("Sukapura", "sukapura");
    check_family("bogus", "bogus");

    CHECK(dms_libreoffice_style_available("sukapura_dark", available, count));
    CHECK(!dms_libreoffice_style_available("yaru_dark", available, count));

    check_style(DMS_MODE_LIGHT, "papirus", available, count, "papirus");
    check_style(DMS_MODE_DARK, "papirus", available, count, "papirus_dark");
    check_style(DMS_MODE_LIGHT, "sukapura", available, count, "sukapura");
    check_style(DMS_MODE_DARK, "sukapura", available, count, "sukapura_dark");
    check_style(DMS_MODE_DARK, "yaru", available, count, "yaru");
    check_style(DMS_MODE_DARK, "bogus", available, count, "bogus");
    check_style(DMS_MODE_DARK, "breeze_svg", available, count, "breeze_dark_svg");
    check_style(DMS_MODE_DARK, "breeze_dark", available, count, "breeze_dark");
    check_style(DMS_MODE_DARK, "colibre", NULL, 0, "colibre_dark");
    check_style(DMS_MODE_NONE, "papirus", available, count, "");

    CHECK(!dms_should_apply("dark:papirus_dark", DMS_MODE_DARK, "papirus_dark", false));
    CHECK(dms_should_apply("dark:papirus", DMS_MODE_DARK, "papirus_dark", false));
    CHECK(dms_should_apply("light:papirus", DMS_MODE_LIGHT, "papirus", true));
}

static void test_libreoffice_config_family(void)
{
    char *family;

    family = dms_libreoffice_config_family(NULL);
    CHECK(strcmp(family, "papirus") == 0);
    free(family);
    family = dms_libreoffice_config_family("# no family here\n");
    CHECK(strcmp(family, "papirus") == 0);
    free(family);
    family = dms_libreoffice_config_family("family = Breeze\n");
    CHECK(strcmp(family, "breeze") == 0);
    free(family);
    family = dms_libreoffice_config_family("icon-theme=x\nfamily=colibre\n");
    CHECK(strcmp(family, "colibre") == 0);
    free(family);
    family = dms_libreoffice_config_family("family=sukapura\n");
    CHECK(strcmp(family, "sukapura") == 0);
    free(family);
    family = dms_libreoffice_config_family("family=bogus\n");
    CHECK(strcmp(family, "bogus") == 0);
    free(family);
}

static void test_libreoffice_palette(void)
{
    DmsPalette dark = {0};
    DmsPalette light = {0};
    DmsPalette fallback = {0};
    DmsPalette changed;

    dms_palette_from_text(libreoffice_sample_scheme, DMS_MODE_DARK, &dark);
    CHECK(dark.color[DMS_LO_WINDOW_COLOR] == 66051);
    CHECK(dark.color[DMS_LO_WINDOW_TEXT_COLOR] == 263430);
    CHECK(dark.color[DMS_LO_BASE_COLOR] == 658188);
    CHECK(dark.color[DMS_LO_BUTTON_COLOR] == 1645083);
    CHECK(dark.color[DMS_LO_ACCENT_COLOR] == 2039841);
    CHECK(dark.color[DMS_LO_DISABLED_COLOR] == 855567);
    CHECK(dark.color[DMS_LO_SEPARATOR_COLOR] == 460809);
    CHECK(dark.color[DMS_LO_MENU_BAR_COLOR] == 2434599);
    CHECK(dark.color[DMS_LO_INACTIVE_COLOR] == 2829357);
    CHECK(dark.color[DMS_LO_LINKS] == 1250325);
    CHECK(dark.color[DMS_LO_LINKS_VISITED] == 1447704);
    CHECK(dark.color[DMS_LO_DOC_COLOR] == 16777215);
    CHECK(dark.color[DMS_LO_FONT_COLOR] == 1776411);

    dms_palette_from_text(NULL, DMS_MODE_LIGHT, &fallback);
    CHECK(fallback.color[DMS_LO_WINDOW_COLOR] == 16777215);
    CHECK(fallback.color[DMS_LO_BASE_COLOR] == 16777215);
    CHECK(fallback.color[DMS_LO_ACCENT_COLOR] == 8236707);
    CHECK(fallback.color[DMS_LO_DOC_COLOR] == 16777215);

    changed = dark;
    changed.color[DMS_LO_ACCENT_COLOR]++;
    CHECK(dms_palette_fingerprint(&changed) != dms_palette_fingerprint(&dark));

    dms_palette_from_text(libreoffice_sample_scheme, DMS_MODE_LIGHT, &light);
    CHECK(light.color[DMS_LO_WINDOW_COLOR] == 66051);
}

static void test_papirus_shades(void)
{
    static const char *const dark_scheme =
        "[Colors:Selection]\n"
        "BackgroundNormal=125,174,163\n"
        "BackgroundAlternate=53,90,88\n"
        "ForegroundNormal=27,27,27\n";
    static const char *const light_scheme =
        "[Colors:Selection]\n"
        "BackgroundNormal=69,112,122\n"
        "BackgroundAlternate=79,127,141\n"
        "ForegroundNormal=242,229,188\n";
    DmsPalette palette = {0};
    unsigned int body = 0;
    unsigned int edge = 0;
    unsigned int glyph = 0;

    dms_palette_from_text(dark_scheme, DMS_MODE_DARK, &palette);
    dms_papirus_shades(&palette, &body, &edge, &glyph);
    CHECK(body == 0x7daea3);
    CHECK(edge == 0x355a58);
    CHECK(glyph == 0x1b1b1b);

    dms_palette_from_text(light_scheme, DMS_MODE_LIGHT, &palette);
    dms_papirus_shades(&palette, &body, &edge, &glyph);
    CHECK(body == 0x4f7f8d);
    CHECK(edge == 0x45707a);
    CHECK(glyph == 0xf2e5bc);

    dms_papirus_shades(NULL, &body, &edge, &glyph);
    CHECK(body == 0x4f7f8d);
}

static void test_libreoffice_xcu_patch(void)
{
    const char *base =
        "<?xml version=\"1.0\"?>\n"
        "<oor:items xmlns:oor=\"http://openoffice.org/2001/registry\">\n"
        "<item oor:path=\"/org.openoffice.Office.Common/Misc\"><prop "
        "oor:name=\"SymbolStyle\" oor:op=\"fuse\"><value>colibre</value></prop></item>\n"
        "</oor:items>\n";
    char *patched = dms_libreoffice_patch_xcu(base, "papirus_dark");
    char *second;
    char *third;
    char *count;

    CHECK(patched != NULL);
    if (!patched) {
        return;
    }
    CHECK(strstr(patched, "<value>papirus_dark</value>") != NULL);
    CHECK(strstr(patched, "colibre") == NULL);
    CHECK(strstr(patched, "</item><prop") == NULL);
    count = patched;
    int occurrences = 0;
    while ((count = strstr(count, "oor:name=\"SymbolStyle\"")) != NULL) {
        occurrences++;
        count += strlen("oor:name=\"SymbolStyle\"");
    }
    CHECK(occurrences == 1);

    second = dms_libreoffice_patch_xcu(
        "<?xml version=\"1.0\"?>\n"
        "<oor:items xmlns:oor=\"http://openoffice.org/2001/registry\">\n"
        "<item oor:path=\"/org.openoffice.Office.Common/Misc\"><prop "
        "oor:name=\"FirstRun\" oor:op=\"fuse\"><value>false</value></prop></item>\n"
        "</oor:items>\n",
        "papirus");
    CHECK(second != NULL);
    if (second) {
        CHECK(strstr(second, "oor:name=\"SymbolStyle\"") != NULL);
        CHECK(strstr(second, "<value>papirus</value>") != NULL);
        CHECK(strstr(second, "</item><prop") == NULL);
        count = strstr(second, "oor:name=\"SymbolStyle\"");
        CHECK(count != NULL && strstr(count, "</item>") != NULL);
        free(second);
    }

    third = dms_libreoffice_patch_xcu(
        "<?xml version=\"1.0\"?>\n"
        "<oor:items xmlns:oor=\"http://openoffice.org/2001/registry\">\n"
        "<item oor:path=\"/org.openoffice.Office.Common/Misc\"><prop "
        "oor:name=\"FirstRun\" oor:op=\"fuse\"><value>false</value></prop></item>\n"
        "<item oor:path=\"/org.openoffice.Office.Common/Misc\"><prop "
        "oor:name=\"SymbolStyle\" oor:op=\"fuse\"><value>papirus</value></prop></item>\n"
        "</oor:items>\n",
        "colibre_dark");
    CHECK(third != NULL);
    if (third) {
        CHECK(strstr(third, "<value>colibre_dark</value>") != NULL);
        CHECK(strstr(third, "papirus") == NULL);
        CHECK(strstr(third, "</item><prop") == NULL);
        occurrences = 0;
        count = third;
        while ((count = strstr(count, "oor:name=\"SymbolStyle\"")) != NULL) {
            occurrences++;
            count += strlen("oor:name=\"SymbolStyle\"");
        }
        CHECK(occurrences == 1);
        free(third);
    }
    free(patched);
}

static char *strip_named_props(const char *xml, const char *name)
{
    char needle[128];
    char *out;
    const char *cursor;
    size_t used = 0;

    snprintf(needle, sizeof(needle), "<prop oor:name=\"%s\" oor:op=\"fuse\">", name);
    out = malloc(strlen(xml) + 1);
    if (!out) {
        return NULL;
    }
    cursor = xml;
    while (*cursor) {
        const char *at = strstr(cursor, needle);
        if (!at) {
            strcpy(out + used, cursor);
            used += strlen(cursor);
            break;
        }
        memcpy(out + used, cursor, (size_t)(at - cursor));
        used += (size_t)(at - cursor);
        const char *end = strstr(at, "</prop>");
        cursor = end ? end + strlen("</prop>") : at + strlen(needle);
    }
    out[used] = '\0';
    return out;
}

static void test_libreoffice_profile_current(void)
{
    const char *base =
        "<?xml version=\"1.0\"?>\n"
        "<oor:items xmlns:oor=\"http://openoffice.org/2001/registry\">\n"
        "</oor:items>\n";
    char *styled;
    char *full;
    char *stripped;
    DmsPalette palette;

    dms_palette_from_text(NULL, DMS_MODE_DARK, &palette);
    CHECK(!dms_libreoffice_profile_current(NULL, DMS_MODE_DARK, "papirus_dark", &palette));
    CHECK(!dms_libreoffice_profile_current(base, DMS_MODE_DARK, "papirus_dark", &palette));
    styled = dms_libreoffice_patch_xcu(base, "papirus_dark");
    CHECK(styled != NULL);
    if (!styled) {
        return;
    }
    full = dms_libreoffice_patch_xcu_appearance(styled, DMS_MODE_DARK, NULL);
    free(styled);
    CHECK(full != NULL);
    if (!full) {
        return;
    }
    CHECK(dms_libreoffice_profile_current(full, DMS_MODE_DARK, "papirus_dark", NULL));
    stripped = strip_named_props(full, "Light");
    CHECK(stripped != NULL);
    if (stripped) {
        CHECK(!dms_libreoffice_profile_current(stripped, DMS_MODE_DARK, "papirus_dark", NULL));
        free(stripped);
    }
    stripped = strip_named_props(full, "Dark");
    CHECK(stripped != NULL);
    if (stripped) {
        CHECK(!dms_libreoffice_profile_current(stripped, DMS_MODE_DARK, "papirus_dark", NULL));
        free(stripped);
    }
    free(full);
}

static void test_libreoffice_xcu_appearance_patch(void)
{
    const char *base =
        "<?xml version=\"1.0\"?>\n"
        "<oor:items xmlns:oor=\"http://openoffice.org/2001/registry\">\n"
        "<item oor:path=\"/org.openoffice.Office.Common/Appearance\"><prop "
        "oor:name=\"ApplicationAppearance\" oor:op=\"fuse\"><value>0</value></prop></item>\n"
        "<item oor:path=\"/org.openoffice.Office.UI/ColorScheme\"><prop "
        "oor:name=\"CurrentColorScheme\" oor:op=\"fuse\">"
        "<value>COLOR_SCHEME_LIBREOFFICE_AUTOMATIC</value></prop></item>\n"
        "</oor:items>\n";
    char *dark;
    char *light;
    char *same;

    CHECK(dms_libreoffice_patch_xcu_appearance(NULL, DMS_MODE_DARK, NULL) == NULL);
    CHECK(dms_libreoffice_patch_xcu_appearance(base, DMS_MODE_NONE, NULL) == NULL);

    dark = dms_libreoffice_patch_xcu_appearance(base, DMS_MODE_DARK, NULL);
    CHECK(dark != NULL);
    if (!dark) {
        return;
    }
    CHECK(count_occurrences(dark, "oor:name=\"ApplicationAppearance\"") == 1);
    CHECK(count_occurrences(dark, "oor:name=\"CurrentColorScheme\"") == 1);
    CHECK(count_occurrences(dark, "<value>2</value>") == 1);
    CHECK(count_occurrences(dark, "COLOR_SCHEME_LIBREOFFICE_DARK") == 35);
    CHECK(strstr(dark, "COLOR_SCHEME_LIBREOFFICE_AUTOMATIC") == NULL);
    CHECK(strstr(dark, "<value>0</value>") == NULL);
    CHECK(strstr(dark, "</item><prop") == NULL);
    CHECK(strstr(dark, "oor:name=\"UseOnlyWhiteDocBackground\" oor:op=\"fuse\">"
                       "<value>true</value>") != NULL);
    CHECK(strstr(dark, "oor:name=\"LibreOfficeTheme\" oor:op=\"fuse\">"
                       "<value>1</value>") != NULL);
    CHECK(strstr(dark, "/COLOR_SCHEME_LIBREOFFICE_DARK/WindowColor\"><prop "
                       "oor:name=\"Color\" oor:op=\"fuse\"><value>3289135</value>") != NULL);
    CHECK(strstr(dark, "/COLOR_SCHEME_LIBREOFFICE_DARK/DocColor\"><prop "
                       "oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value>") != NULL);
    CHECK(strstr(dark, "/COLOR_SCHEME_LIBREOFFICE_DARK/BaseColor\"><prop "
                       "oor:name=\"Color\" oor:op=\"fuse\"><value>1776411</value>") != NULL);
    CHECK(strstr(dark, "/COLOR_SCHEME_LIBREOFFICE_DARK/AppBackground\"><prop "
                       "oor:name=\"Color\" oor:op=\"fuse\"><value>3289135</value>") != NULL);
    CHECK(strstr(dark, "/COLOR_SCHEME_LIBREOFFICE_DARK/FontColor\"><prop "
                       "oor:name=\"Color\" oor:op=\"fuse\"><value>1776411</value>") != NULL);
    CHECK(strstr(dark, "/COLOR_SCHEME_LIBREOFFICE_DARK/DocBoundaries\"><prop "
                       "oor:name=\"Color\" oor:op=\"fuse\"><value>12632256</value>") != NULL);
    CHECK(count_occurrences(dark, "oor:name=\"Color\"") == 34);
    CHECK(count_occurrences(dark, "oor:name=\"Light\"") == 34);
    CHECK(count_occurrences(dark, "oor:name=\"Dark\"") == 34);
    CHECK(strstr(dark, "oor:name=\"Dark\" oor:op=\"fuse\"><value>16777215</value>") != NULL);
    CHECK(strstr(dark, "oor:name=\"Dark\" oor:op=\"fuse\"><value>1776411</value>") != NULL);

    light = dms_libreoffice_patch_xcu_appearance(dark, DMS_MODE_LIGHT, NULL);
    CHECK(light != NULL);
    if (light) {
        CHECK(count_occurrences(light, "oor:name=\"ApplicationAppearance\"") == 1);
        CHECK(count_occurrences(light, "oor:name=\"CurrentColorScheme\"") == 1);
        CHECK(count_occurrences(light, "<value>1</value>") == 2);
        CHECK(count_occurrences(light, "COLOR_SCHEME_LIBREOFFICE_LIGHT") == 35);
        CHECK(strstr(light, "<value>2</value>") == NULL);
        CHECK(strstr(light, "</item><prop") == NULL);
        CHECK(strstr(light, "oor:name=\"UseOnlyWhiteDocBackground\" oor:op=\"fuse\">"
                            "<value>true</value>") != NULL);
        CHECK(strstr(light, "/COLOR_SCHEME_LIBREOFFICE_LIGHT/WindowColor\"><prop "
                            "oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value>") != NULL);
        CHECK(strstr(light, "/COLOR_SCHEME_LIBREOFFICE_LIGHT/DocColor\"><prop "
                            "oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value>") != NULL);
        CHECK(strstr(light, "/COLOR_SCHEME_LIBREOFFICE_LIGHT/BaseColor\"><prop "
                            "oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value>") != NULL);
        CHECK(strstr(light, "/COLOR_SCHEME_LIBREOFFICE_LIGHT/AppBackground\"><prop "
                            "oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value>") != NULL);
        CHECK(count_occurrences(light, "oor:name=\"Color\"") == 68);
        CHECK(count_occurrences(light, "oor:name=\"Light\"") == 68);
        CHECK(count_occurrences(light, "oor:name=\"Dark\"") == 68);
        CHECK(strstr(light, "/COLOR_SCHEME_LIBREOFFICE_LIGHT/WindowColor\"><prop "
                            "oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value>") != NULL);
    }

    same = dms_libreoffice_patch_xcu_appearance(dark, DMS_MODE_DARK, NULL);
    CHECK(same != NULL);
    if (same) {
        CHECK(count_occurrences(same, "oor:name=\"ApplicationAppearance\"") == 1);
        CHECK(count_occurrences(same, "oor:name=\"CurrentColorScheme\"") == 1);
        CHECK(count_occurrences(same, "oor:name=\"Color\"") == 34);
        CHECK(count_occurrences(same, "oor:name=\"Light\"") == 34);
        CHECK(count_occurrences(same, "oor:name=\"Dark\"") == 34);
        CHECK(count_occurrences(same, "oor:name=\"UseOnlyWhiteDocBackground\"") == 1);
    }

    free(same);
    free(light);
    free(dark);
}

static void make_dirs(const char *path)
{
    char copy[PATH_MAX];
    char *cursor;

    snprintf(copy, sizeof(copy), "%s", path);
    for (cursor = copy + 1; *cursor; cursor++) {
        if (*cursor == '/') {
            *cursor = '\0';
            mkdir(copy, 0700);
            *cursor = '/';
        }
    }
    mkdir(copy, 0700);
}

static void write_state(const char *path, const char *value, time_t stamp)
{
    FILE *file = fopen(path, "w");
    struct timespec times[2];

    CHECK(file != NULL);
    if (!file) {
        return;
    }
    fputs(value, file);
    fclose(file);
    times[0].tv_sec = times[1].tv_sec = stamp;
    times[0].tv_nsec = times[1].tv_nsec = 0;
    utimensat(AT_FDCWD, path, times, 0);
}

static void test_newest_state_file(void)
{
    char root[] = "/tmp/dms-companion-core-XXXXXX";
    char *base = mkdtemp(root);
    char old_path[PATH_MAX];
    char new_path[PATH_MAX];
    char found[PATH_MAX];
    char cleanup[PATH_MAX + 32];

    CHECK(base != NULL);
    if (!base) {
        return;
    }
    snprintf(old_path, sizeof(old_path), "%s/alpha/.local/state/bluetooth", base);
    snprintf(new_path, sizeof(new_path), "%s/beta/.local/state/bluetooth", base);
    make_dirs(old_path);
    make_dirs(new_path);
    strcat(old_path, "/power");
    strcat(new_path, "/power");
    write_state(old_path, "true", 1000);
    write_state(new_path, "false", 2000);

    CHECK(dms_find_newest_state_file(base, found, sizeof(found)));
    CHECK(strstr(found, "beta") != NULL);

    snprintf(cleanup, sizeof(cleanup), "rm -rf '%s'", base);
    if (system(cleanup) != 0) {
        fprintf(stderr, "cleanup failed: %s\n", cleanup);
    }
}

static void test_panel_config(void)
{
    DmsPanelConfig config;

    CHECK(dms_parse_panel_config(NULL, &config));
    CHECK(config.autohide && !config.fullscreen_only && config.reveal_delay == 150);
    CHECK(strcmp(config.selector, "index") == 0 && strcmp(config.value, "0") == 0);

    CHECK(dms_parse_panel_config(
        "[panel]\nautohide=false\nfullscreen_only=true\nreveal_delay=350\nselector=id\nvalue=main\n",
        &config));
    CHECK(!config.autohide && config.fullscreen_only && config.reveal_delay == 350);
    CHECK(strcmp(config.selector, "id") == 0 && strcmp(config.value, "main") == 0);

    CHECK(!dms_parse_panel_config("fullscreen_only=maybe\n", &config));
    CHECK(!dms_parse_panel_config("reveal_delay=9000\n", &config));
    CHECK(!dms_parse_panel_config("selector=bogus\n", &config));
    CHECK(!dms_parse_panel_config("value=bad value\n", &config));
    CHECK(dms_parse_bool("YES", false));
    CHECK(!dms_parse_bool("no", true));
}

int main(void)
{
    test_parse_dms_value();
    test_panel_config();
    test_color_scheme();
    test_workspaces();
    test_flatpak_apps();
    test_should_apply();
    test_libreoffice_style();
    test_libreoffice_config_family();
    test_libreoffice_palette();
    test_papirus_shades();
    test_libreoffice_xcu_patch();
    test_libreoffice_xcu_appearance_patch();
    test_libreoffice_profile_current();
    test_newest_state_file();

    if (failures) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    puts("core tests: OK");
    return 0;
}
