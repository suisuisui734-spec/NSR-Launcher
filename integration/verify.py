#!/usr/bin/env python3
"""Verify NSR integration source and the packaged standalone APK."""
from __future__ import annotations

import json
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APP_MAIN = ROOT / "vendor/official-winlator/app/app/src/main"
APK = ROOT / "vendor/official-winlator/app/app/build/outputs/apk/debug/app-debug.apk"
PROFILE = ROOT / "integration/assets/inputcontrols/profiles/controls-9001.icp"

REQUIRED_SOURCE_MARKERS = {
    APP_MAIN / "java/com/winlator/MainActivity.java": (
        "R.id.menu_item_nsr",
        "new NSRLauncherFragment()",
    ),
    APP_MAIN / "java/com/winlator/NSRLauncherFragment.java": (
        "hasSavedLaunchConfiguration()",
        'putExtra("exec_path", executablePath)',
        'putExtra("nsr_controls_profile_id", "9001")',
    ),
    APP_MAIN / "java/com/winlator/XServerDisplayActivity.java": (
        "nsr_controls_profile_id",
        "showInputControls(nsrProfile)",
    ),
    APP_MAIN / "java/com/winlator/inputcontrols/InputControlsManager.java": (
        "profileIdConflict",
        "updateExistingProfiles",
    ),
}

def fail(message: str) -> None:
    raise SystemExit(f"NSR verification failed: {message}")

def verify_sources() -> None:
    for path, markers in REQUIRED_SOURCE_MARKERS.items():
        if not path.is_file():
            fail(f"missing integrated source: {path.relative_to(ROOT)}")
        source = path.read_text(encoding="utf-8")
        missing = [marker for marker in markers if marker not in source]
        if missing:
            fail(f"{path.relative_to(ROOT)} is missing markers: {missing}")

    if not PROFILE.is_file():
        fail("bundled NSR control profile is missing")
    try:
        profile = json.loads(PROFILE.read_text(encoding="utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        fail(f"control profile is not valid JSON: {exc}")
    if profile.get("id") != 9001 or not profile.get("elements"):
        fail("control profile must have ID 9001 and at least one control element")

def verify_apk() -> None:
    if not APK.is_file() or APK.stat().st_size == 0:
        fail(f"APK missing or empty: {APK}")
    expected_profile = PROFILE.read_bytes()
    with zipfile.ZipFile(APK) as archive:
        corrupt_entry = archive.testzip()
        if corrupt_entry:
            fail(f"corrupt APK entry: {corrupt_entry}")
        names = set(archive.namelist())
        abis = {
            name.split("/")[1]
            for name in names
            if name.startswith("lib/") and len(name.split("/")) > 2
        }
        if "arm64-v8a" not in abis:
            fail(f"arm64-v8a native libraries not found; detected: {sorted(abis)}")
        unexpected = abis - {"arm64-v8a"}
        if unexpected:
            fail(f"unexpected native ABIs: {sorted(unexpected)}")
        profile_path = "assets/inputcontrols/profiles/controls-9001.icp"
        if profile_path not in names:
            fail(f"bundled control profile missing from APK: {profile_path}")
        if archive.read(profile_path) != expected_profile:
            fail("APK control profile differs from the validated source profile")
        if not any(name.startswith("classes") and name.endswith(".dex") for name in names):
            fail("APK contains no DEX bytecode")

    print("Verified NSR source integration, control profile, APK integrity, and ARM64-only native ABI.")
    print(f"APK size: {APK.stat().st_size:,} bytes")

if __name__ == "__main__":
    verify_sources()
    if "--sources-only" not in sys.argv:
        verify_apk()
