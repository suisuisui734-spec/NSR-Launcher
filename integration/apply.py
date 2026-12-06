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

# Install the NSR gamepad layout into Winlator's own profile system.
PROFILE_SOURCE = Path(__file__).parent / "assets/inputcontrols/profiles/controls-9001.icp"
PROFILE_TARGET = APP / "assets/inputcontrols/profiles/controls-5.icp"
PROFILE_TARGET.parent.mkdir(parents=True, exist_ok=True)
shutil.copy2(PROFILE_SOURCE, PROFILE_TARGET)

INPUT_MANAGER = JAVA_DIR / "inputcontrols/InputControlsManager.java"
XSERVER_DISPLAY = JAVA_DIR / "XServerDisplayActivity.java"

manager = INPUT_MANAGER.read_text(encoding="utf-8")
method_start = "    private void copyAssetProfilesIfNeeded() {"
method_end = "    public void loadProfiles(boolean ignoreTemplates) {"
start = manager.find(method_start)
end = manager.find(method_end, start)
if start < 0 or end < 0:
    raise SystemExit("InputControlsManager profile-copy anchor changed; refusing to patch.")
replacement = """    private void copyAssetProfilesIfNeeded() {
        File profilesDir = InputControlsManager.getProfilesDir(context);
        SharedPreferences preferences = PreferenceManager.getDefaultSharedPreferences(context);
        int newVersion = AppUtils.getVersionCode(context);
        int oldVersion = preferences.getInt("inputcontrols_app_version", 0);
        boolean updateExistingProfiles = oldVersion != newVersion;

        try {
            AssetManager assetManager = context.getAssets();
            String[] assetFiles = assetManager.list("inputcontrols/profiles");
            if (assetFiles == null) return;

            File[] existingFiles = profilesDir.listFiles();
            for (String assetFile : assetFiles) {
                String assetPath = "inputcontrols/profiles/" + assetFile;
                ControlsProfile originProfile = loadProfile(context, assetManager.open(assetPath));
                if (originProfile == null) continue;

                File targetFile = new File(profilesDir, assetFile);
                boolean matchingProfileFound = false;
                boolean profileIdConflict = false;
                if (existingFiles != null) {
                    for (File existingFile : existingFiles) {
                        if (!existingFile.isFile()) continue;
                        ControlsProfile existingProfile = loadProfile(context, existingFile);
                        if (existingProfile == null) continue;
                        if (originProfile.id == existingProfile.id) {
                            if (originProfile.getName().equals(existingProfile.getName())) {
                                targetFile = existingFile;
                                matchingProfileFound = true;
                            }
                            else profileIdConflict = true;
                            break;
                        }
                    }
                }

                // Never overwrite a user-created profile that happens to use the reserved ID.
                if (profileIdConflict && !matchingProfileFound) continue;

                // New bundled profiles are installed even when the user already has profiles.
                // Existing profiles are only refreshed when the app version changes.
                if (!matchingProfileFound || updateExistingProfiles) {
                    FileUtils.copy(context, assetPath, targetFile);
                }
            }
            preferences.edit().putInt("inputcontrols_app_version", newVersion).apply();
        }
        catch (IOException ignored) {
            // Keep existing user profiles intact if an optional bundled profile cannot be copied.
        }
    }

"""
manager = manager.slice(0,start)+replacement+manager.slice(end);
INPUT_MANAGER.write_text(manager,encoding="utf-8");

const xserver=XSERVER_DISPLAY.read_text(encoding="utf-8");
const debugAnchor="        if (MainActivity.DEBUG_MODE) rootView.addView(AppUtils.createDebugMsgTextView(this));";
if(!xserver.includes(debugAnchor)) throw new Error("XServerDisplayActivity setupUI anchor missing");
const autoProfile = `        String nsrControlsProfileId = getIntent().getStringExtra("nsr_controls_profile_id");
        if (nsrControlsProfileId != null && !nsrControlsProfileId.isEmpty()) {
            try {
                ControlsProfile nsrProfile = inputControlsManager.getProfile(Integer.parseInt(nsrControlsProfileId));
                if (nsrProfile != null) showInputControls(nsrProfile);
            }
            catch (NumberFormatException ignored) {
                // Ignore malformed optional NSR profile identifiers and keep Winlator defaults.
            }
        }

`;
const patched=xserver.replace(debugAnchor,autoProfile+debugAnchor);
XSERVER_DISPLAY.writeText(patched,encoding="utf-8");

print("Applied NSR in-process launcher screen to the pinned Official Winlator app.")
