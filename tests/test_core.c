#include <stdio.h>
#include <string.h>

#include "core.h"

static int failures = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #cond);        \
            failures++;                                                        \
        }                                                                      \
    } while (0)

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
        {3, hdmi, false}, {1, hdmi, true}, {2, hdmi, false}, {9, edp, true}};
    Workspace selected[8];
    size_t count = dms_select_workspaces(all, 4, hdmi, selected, 8);
    int target = 0;

    CHECK(count == 3);
    CHECK(selected[0].idx == 1 && selected[1].idx == 2 && selected[2].idx == 3);
    CHECK(dms_workspace_target(selected, count, "next", &target) && target == 2);
    CHECK(dms_workspace_target(selected, count, "prev", &target) && target == 3);

    Workspace sparse[] = {{1, hdmi, false}, {4, hdmi, true}, {7, hdmi, false}};
    CHECK(dms_workspace_target(sparse, 3, "next", &target) && target == 7);
    CHECK(dms_workspace_target(sparse, 3, "prev", &target) && target == 1);

    Workspace one[] = {{1, hdmi, true}};
    CHECK(!dms_workspace_target(one, 1, "next", &target));
    CHECK(!dms_workspace_target(one, 1, "bogus", &target));

    Workspace unfocused[] = {{1, hdmi, false}, {2, hdmi, false}};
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

int main(void)
{
    test_parse_dms_value();
    test_color_scheme();
    test_workspaces();
    test_flatpak_apps();
    test_should_apply();

    if (failures) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    puts("core tests: OK");
    return 0;
}
