"""Create an ESP Web Tools manifest from the actual ESP-IDF build.

Use ranges from the merged image (with ESP-IDF's patched flash headers),
but do not write its padding across the NVS partition or other gaps.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil

build = Path("firmware/build")
site = Path("site")
site.mkdir(exist_ok=True)
merged = (build / "stackchan-merged.bin").read_bytes()
args = json.loads((build / "flasher_args.json").read_text())
version = re.search(r'set\(PROJECT_VER\s+"([^"]+)"\)', Path("firmware/CMakeLists.txt").read_text()).group(1)

parts = []
previous_end = 0
for addr, filename in sorted(args["flash_files"].items(), key=lambda item: int(item[0], 0)):
    offset = int(addr, 0)
    original = (build / filename).read_bytes()
    end = offset + len(original)
    assert original and end <= len(merged), (offset, filename, end)
    assert offset % 4096 == 0 and offset >= previous_end, (offset, filename)
    # NVS (0x9000..0xd000) is deliberately not included in the installer.
    assert end <= 0x9000 or offset >= 0xd000, ("NVS overlap", filename)
    # Validate that the merged image corresponds to the input. The ESP image
    # header and its digest may have been patched by esptool at merge time.
    data = merged[offset:end]
    if data != original:
        assert original[0] == 0xe9 and data[0] == 0xe9, ("Unexpected merge change", filename)
    path = f"flash-{offset:06x}.bin"
    (site / path).write_bytes(data)
    parts.append({"path": path, "offset": offset})
    previous_end = (end + 4095) // 4096 * 4096

assert {0, 0x8000, 0x20000}.issubset({p["offset"] for p in parts}), parts
manifest = {
    "name": "StackChan EMO",
    "version": version,
    "new_install_prompt_erase": True,
    "builds": [{"chipFamily": "ESP32-S3", "improv": False, "parts": parts}],
}
(site / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
(site / "build.json").write_text(json.dumps({
    "version": version,
    "commit": os.environ.get("GITHUB_SHA", "local"),
    "upstream_baseline": "28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400",
}, indent=2) + "\n")
shutil.copyfile(build / "stackchan-merged.bin", site / "stackchan-merged.bin")
files = sorted(p for p in site.iterdir() if p.is_file() and p.name != "SHA256SUMS.txt")
(site / "SHA256SUMS.txt").write_text("".join(
    f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in files
))
print(f"Packaged StackChan {version}: {len(parts)} flash ranges")
