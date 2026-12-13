"""Package a tested plugin bundles and the corresponding, offline-buildable source."""
import argparse
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import urllib.request
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
CMAKE = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
VERSION = re.search(r"project\(SpatVerb VERSION ([0-9.]+)", CMAKE)[1]
URL = re.search(r'set\(JUCE_URL (https://\S+)', CMAKE)[1]
SHA = re.search(r'URL_HASH SHA256=([0-9a-fA-F]{64})', CMAKE)[1].lower()
NAME = f"SpatVerb-{VERSION}"
MODULE = {
    "Windows-x64": "x86_64-win/SpatVerb.vst3",
    "Linux-x86_64": "x86_64-linux/SpatVerb.so",
    "macOS-universal": "MacOS/SpatVerb",
}
INSTALL = {
    "Windows-x64": r"%LOCALAPPDATA%\Programs\Common\VST3",
    "Linux-x86_64": "~/.vst3",
    "macOS-universal": "~/Library/Audio/Plug-Ins/VST3",
}
NOTICES = [
    "juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt",
    "juce_core/zip/zlib/LICENSE",
    "juce_graphics/image_formats/pnglib/LICENSE",
    "juce_graphics/image_formats/jpglib/README",
    "juce_graphics/fonts/harfbuzz/COPYING",
    "juce_graphics/unicode/sheenbidi/LICENSE",
]


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT).decode().strip()


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def package_source(dest, rev, archive):
    if not archive.exists():
        archive.parent.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(URL, timeout=120) as response:
            archive.write_bytes(response.read())
    if digest(archive) != SHA:
        raise ValueError("The JUCE archive does not match the checksum in CMakeLists.txt")
    source = dest / f"{NAME}-source.zip"
    folder = f"{NAME}/"
    git("-c", "core.autocrlf=false", "archive", "--format=zip", "--prefix=" + folder,
        "--output=" + str(source.resolve()), rev)
    # Include the exact upstream archive consumed by FetchContent. No checkout,
    # build cache, ignored files or machine-specific paths enter the source tree.
    with ZipFile(source, "a") as z:
        # Normalise timestamps so the same source can accompany all targets.
        z.writestr(ZipInfo(folder + "build/JUCE.zip"), archive.read_bytes())
        z.writestr(ZipInfo(folder + "SOURCE.txt"), f"""SpatVerb {VERSION} · {rev}
The combined plugins are distributed under GNU AGPL version 3.
See docs/licenses/AGPL-3.0.txt and docs/build.md.
The original project code remains MIT licensed.

Build from this directory with the prerequisites for your platform:
cmake -S . -B build/ci -DCMAKE_BUILD_TYPE=Release
cmake --build build/ci --config Release

The included build/JUCE.zip is selected automatically. See .github/workflows/plugins.yml
for the platform-specific options, including both architectures on macOS.
""")


def plugin_bundles(build, platform):
    if platform == "macOS-universal":
        au = build / "SpatVerbAU_artefacts/Release/AU/SpatVerb.component"
        if not (au / "Contents/MacOS/SpatVerb").is_file():
            raise ValueError("Missing Audio Unit")
        yield au
    if platform == "Linux-x86_64":
        lv2 = build / "SpatVerb_artefacts/Release/LV2/SpatVerb.lv2"
        if not (lv2 / "manifest.ttl").is_file() or not list(lv2.glob("*.so")):
            raise ValueError("Incomplete LV2 bundle")
        meta = "\n".join(p.read_text(encoding="utf-8") for p in lv2.glob("*.ttl"))
        for kind in ("InputPort", "OutputPort"):
            if len(re.findall(r"lv2:" + kind + r"\s*,\s*lv2:AudioPort", meta)) != 36:
                raise ValueError("Expected 36 LV2 audio ports per direction")
        yield lv2
    yield build / "SpatVerb_artefacts/Release/VST3/SpatVerb.vst3"


def package_plugin(dest, rev, build, platform):
    bundle = build / "SpatVerb_artefacts/Release/VST3/SpatVerb.vst3"
    module = bundle / "Contents" / MODULE[platform]
    manifest = (bundle / "Contents/Resources/moduleinfo.json").read_text(encoding="utf-8")
    if not module.is_file() or not module.stat().st_size:
        raise ValueError(f"Missing VST3 module {module}")
    if not re.search(r'"Version"\s*:\s*"' + re.escape(VERSION) + '"', manifest):
        raise ValueError("VST3 manifest version does not match this source tree")
    juce = build / "_deps/juce-src"
    if platform != "Windows-x64" and not module.stat().st_mode & 0o111:
        raise ValueError("The plugin module is missing its executable bit")
    warning = {
        "Windows-x64": "Unsigned x64 build.",
        "Linux-x86_64": "Built on Ubuntu 22.04 for x86-64. Requires compatible system libraries.",
        "macOS-universal": "Ad-hoc signed test build for Intel and Apple Silicon, targeting macOS 12+.\n"
                           "No Developer ID or Apple notarization. Gatekeeper or your host may block loading.\n"
                           "See the Mac instructions in INSTALL.md before scanning the plugin.",
    }[platform]
    with ZipFile(dest / f"{NAME}-{platform}.zip", "w", ZIP_DEFLATED) as z:
        for folder in plugin_bundles(build, platform):
            for path in sorted(folder.rglob("*")):
                if path.is_file():
                    z.write(path, path.relative_to(folder.parent))
        z.write(ROOT / "docs/install.md", "INSTALL.md")
        z.write(ROOT / "LICENSE", "licenses/SpatVerb-MIT.txt")
        z.write(ROOT / "docs/licenses/AGPL-3.0.txt", "licenses/AGPL-3.0.txt")
        for name in ("Inter", "Cascadia"):
            z.write(ROOT / f"plugin/fonts/{name}-LICENSE.txt", f"licenses/{name}-LICENSE.txt")
        z.write(juce / "LICENSE.md", "licenses/JUCE.md")
        if platform == "macOS-universal":
            z.write(juce / "modules/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt", "licenses/AudioUnitSDK.txt")
        for name in NOTICES:
            z.write(juce / "modules" / name, "licenses/" + name)
        for path in (juce / "modules/juce_audio_processors_headless/format_types/LV2_SDK").glob("*/COPYING"):
            z.write(path, Path("licenses") / path.relative_to(juce / "modules"))
        z.writestr("README.txt", f"""SpatVerb {VERSION} | {platform} | Spatial reverb effect
{warning}

Extract the archive and copy the complete SpatVerb.vst3 folder into
{INSTALL[platform]}
See INSTALL.md for AU on macOS or LV2 on Linux. Rescan effects in your host. SpatVerb outputs Ambisonics. Start with
a 16-channel track and a third-order ACN/SN3D decoder after the effect.
Only route decoded audio to headphones or speakers.

This combined build uses JUCE under GNU AGPL version 3. It is provided
without warranty. See licenses/AGPL-3.0.txt and the included notices.
The original SpatVerb sources are MIT licensed.
Corresponding source including JUCE: {NAME}-source.zip alongside this archive.
https://github.com/hectorC/SpatVerb/tree/{rev}
""")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platform", choices=MODULE)
    parser.add_argument("--build", type=Path, default=ROOT / "build/ci")
    parser.add_argument("--output", type=Path, default=ROOT / "build/packages")
    parser.add_argument("--juce-zip", type=Path, default=ROOT / "build/JUCE.zip")
    args = parser.parse_args()
    rev = git("rev-parse", "HEAD")
    if git("status", "--porcelain", "--untracked-files=no"):
        raise SystemExit("Commit tracked changes before exporting corresponding source.")
    dest = args.output
    dest.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as staging:
        stage = Path(staging)
        package_source(stage, rev, args.juce_zip)
        package_plugin(stage, rev, args.build, args.platform)
        for path in sorted(stage.glob("*.zip")):
            with ZipFile(path) as z:
                if z.testzip():
                    raise ValueError(f"Damaged archive: {path}")
            checksum = f"{digest(path)}  {path.name}\n"
            print(checksum, end="")
            (dest / (path.name + ".sha256")).write_text(checksum, encoding="ascii", newline="\n")
            shutil.copyfile(path, dest / path.name)


if __name__ == "__main__":
    main()
