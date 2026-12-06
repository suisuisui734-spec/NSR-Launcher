#!/usr/bin/env python3
from pathlib import Path
import shutil

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "vendor/official-winlator/app/app/src/main"
JAVA_DIR = APP / "java/com/winlator"
MAIN_ACTIVITY = JAVA_DIR / "MainActivity.java"
MENU = APP / "res/menu/main_menu.xml"
STRINGS = APP / "res/values/strings.xml"

if not MAIN_ACTIVITY.is_file() or not MENU.is_file() or not STRINGS.is_file():
    raise SystemExit("Pinned Official Winlator source layout was not found; refusing a partial patch.")

fragment_source = Path(__file__).parent / "src/main/java/com/winlator/NSRLauncherFragment.java"
shutil.copy2(fragment_source, JAVA_DIR / "NSRLauncherFragment.java")

main = MAIN_ACTIVITY.read_text(encoding="utf-8")
old_default = "int menuItemId = selectedMenuItemId > 0 ? selectedMenuItemId : (showShortcutsFirst ? R.id.menu_item_shortcuts : R.id.menu_item_containers);"
new_default = "int menuItemId = selectedMenuItemId > 0 ? selectedMenuItemId : R.id.menu_item_nsr;"
if old_default not in main:
    raise SystemExit("MainActivity default-navigation anchor changed; refusing to patch.")
main = main.replace(old_default, new_default, 1)

old_switch = "        switch (item.getItemId()) {\n            case R.id.menu_item_shortcuts:"
new_switch = "        switch (item.getItemId()) {\n            case R.id.menu_item_nsr:\n                showFragment(new NSRLauncherFragment());\n                break;\n            case R.id.menu_item_shortcuts:"
if old_switch not in main:
    raise SystemExit("MainActivity navigation-switch anchor changed; refusing to patch.")
main = main.replace(old_switch, new_switch, 1)
MAIN_ACTIVITY.write_text(main, encoding="utf-8")

menu = MENU.read_text(encoding="utf-8")
anchor = '    <group android:checkableBehavior="single">\n'
entry = '        <item android:icon="@drawable/icon_shortcut" android:id="@+id/menu_item_nsr" android:title="@string/nsr_launcher" />\n'
if "menu_item_nsr" not in menu:
    if anchor not in menu:
        raise SystemExit("Main menu anchor changed; refusing to patch.")
    menu = menu.replace(anchor, anchor + entry, 1)
MENU.write_text(menu, encoding="utf-8")

strings = STRINGS.read_text(encoding="utf-8")
if '<string name="nsr_launcher">NSR Launcher</string>' not in strings:
    anchor = '    <string name="app_name">Winlator</string>'
    if anchor not in strings:
        raise SystemExit("App-name string anchor changed; refusing to patch.")
    strings = strings.replace(anchor, '    <string name="app_name">NSR Launcher</string>\n    <string name="nsr_launcher">NSR Launcher</string>', 1)
STRINGS.write_text(strings, encoding="utf-8")

print("Applied NSR in-process launcher screen to the pinned Official Winlator app.")
