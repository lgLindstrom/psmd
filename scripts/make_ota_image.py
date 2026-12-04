#!/usr/bin/env python3
"""Wrap build/psmd.bin in a Matter OTA image (TBD-41).

The version, vendor and product IDs come from the build's sdkconfig, so the
image cannot disagree with the firmware it contains. Build first.

Run from anywhere: python3 scripts/make_ota_image.py
"""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SDKCONFIG = ROOT / "sdkconfig"
BIN = ROOT / "build" / "psmd.bin"
TOOL = (ROOT / "managed_components" / "espressif__esp_matter" / "connectedhomeip"
        / "connectedhomeip" / "src" / "app" / "ota_image_tool.py")


def config(key):
    match = re.search(rf"^{key}=(.*)$", SDKCONFIG.read_text(encoding="utf-8"), re.MULTILINE)
    if not match:
        sys.exit(f"{key} not found in {SDKCONFIG}; build first")
    return match.group(1).strip().strip('"')


def main():
    for path in (SDKCONFIG, BIN, TOOL):
        if not path.exists():
            sys.exit(f"missing {path}; build first")

    vendor = config("CONFIG_DEVICE_VENDOR_ID")
    product = config("CONFIG_DEVICE_PRODUCT_ID")
    version = config("CONFIG_DEVICE_SOFTWARE_VERSION_NUMBER")
    version_str = config("CONFIG_APP_PROJECT_VER")
    output = BIN.with_name(f"psmd-{version_str}.ota")

    command = [sys.executable, str(TOOL), "create",
               "-v", vendor, "-p", product,
               "-vn", version, "-vs", version_str,
               "-da", "sha256", str(BIN), str(output)]
    subprocess.run(command, check=True)
    print(f"{output} ({output.stat().st_size} B)")


if __name__ == "__main__":
    main()
