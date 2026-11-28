import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

import dms_companion as dc


class ParseDmsValueTest(unittest.TestCase):
    def test_strips_quotes_and_line_endings(self):
        self.assertEqual(dc.parse_dms_value('"Papirus-Dark"\r\n'), "Papirus-Dark")

    def test_keeps_sentinel_value(self):
        self.assertEqual(dc.parse_dms_value('"System Default"\n'), "System Default")

    def test_returns_empty_for_empty_output(self):
        self.assertEqual(dc.parse_dms_value("\n"), "")


class ColorSchemeSignalTest(unittest.TestCase):
    signal = (
        "org.freedesktop.portal.Desktop.SettingChanged "
        "'org.gnome.desktop.interface', 'color-scheme', <'prefer-dark'>"
    )

    def test_prefer_dark_maps_to_dark(self):
        self.assertEqual(dc.parse_color_scheme(self.signal), "dark")

    def test_prefer_light_maps_to_light(self):
        line = self.signal.replace("prefer-dark", "prefer-light")
        self.assertEqual(dc.parse_color_scheme(line), "light")

    def test_default_maps_to_light(self):
        line = self.signal.replace("<'prefer-dark'>", "<'default'>")
        self.assertEqual(dc.parse_color_scheme(line), "light")

    def test_unrelated_line_ignored(self):
        self.assertIsNone(dc.parse_color_scheme("some other dbus signal"))

    def test_unrelated_key_ignored(self):
        line = self.signal.replace("color-scheme", "icon-theme")
        self.assertIsNone(dc.parse_color_scheme(line))


class WorkspaceSelectionTest(unittest.TestCase):
    workspaces = [
        {"idx": 3, "output": "HDMI-A-1", "is_focused": False},
        {"idx": 1, "output": "HDMI-A-1", "is_focused": True},
        {"idx": 2, "output": "HDMI-A-1", "is_focused": False},
        {"idx": 9, "output": "eDP-1", "is_focused": True},
    ]

    def test_filters_output_and_sorts_by_idx(self):
        selected = dc.select_workspaces(self.workspaces, "HDMI-A-1")
        self.assertEqual([ws["idx"] for ws in selected], [1, 2, 3])

    def test_next_wraps_to_first(self):
        selected = dc.select_workspaces(self.workspaces, "HDMI-A-1")
        self.assertEqual(dc.workspace_target(selected, "next"), 2)

    def test_prev_wraps_to_last(self):
        selected = dc.select_workspaces(self.workspaces, "HDMI-A-1")
        self.assertEqual(dc.workspace_target(selected, "prev"), 3)

    def test_handles_non_contiguous_indexes(self):
        selected = [{"idx": i, "is_focused": i == 4} for i in (1, 4, 7)]
        self.assertEqual(dc.workspace_target(selected, "next"), 7)

    def test_single_workspace_is_noop(self):
        self.assertIsNone(dc.workspace_target([{"idx": 1}], "next"))

    def test_no_focused_workspace_targets_first(self):
        selected = [{"idx": 1}, {"idx": 2}]
        self.assertEqual(dc.workspace_target(selected, "next"), 1)


class FlatpakListTest(unittest.TestCase):
    def test_parses_app_ids_and_drops_blanks(self):
        output = "org.gnome.Builder\ncom.spotify.Client\n\n"
        self.assertEqual(dc.flatpak_apps(output), ["org.gnome.Builder", "com.spotify.Client"])


class ApplyDecisionTest(unittest.TestCase):
    def test_same_mode_and_theme_is_cached(self):
        self.assertFalse(dc.should_apply("dark:Papirus-Dark", "dark", "Papirus-Dark"))

    def test_changed_theme_applies(self):
        self.assertTrue(dc.should_apply("dark:Papirus", "dark", "Papirus-Dark"))

    def test_changed_mode_applies(self):
        self.assertTrue(dc.should_apply("dark:Papirus-Dark", "light", "Papirus-Light"))

    def test_force_applies_even_when_cached(self):
        self.assertTrue(dc.should_apply("dark:Papirus-Dark", "dark", "Papirus-Dark", force=True))


if __name__ == "__main__":
    unittest.main()
