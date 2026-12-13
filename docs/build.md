# Build and install SpatVerb

All platforms build the VST3 effect. The macOS build adds an Audio Unit and the Linux build adds LV2. See [installation](install.md) for plugin folders and the [user guide](workspaces.md) for monitoring and routing.

Run the commands below from the repository root. A clean checkout downloads the pinned JUCE archive during configuration. The corresponding source ZIP already contains the same archive in `build/JUCE.zip`. CMake verifies its checksum before use. The [editor fonts](../plugin/fonts/README.md) are embedded.

## GitHub Actions

For published builds, use [GitHub Releases](https://github.com/hectorC/SpatVerb/releases). The source ZIP named `SpatVerb-<version>-source.zip` includes JUCE. GitHub’s automatically generated repository archives omit this dependency.

For development builds, open [Build SpatVerb plugins](https://github.com/hectorC/SpatVerb/actions/workflows/plugins.yml) and select a successful run. Signed-in users can download a platform artifact for 30 days. Extract the outer ZIP to find the plugin ZIP, its matching source ZIP and SHA-256 checksums. Use the source ZIP supplied inside the artifact for offline builds.

The [workflow](../.github/workflows/plugins.yml) runs the DSP and editor tests on each native runner. It checks the VST3 manifest, the architecture and signatures of the Mac bundles, Apple’s AU validation, Linux shared libraries and LV2 discovery. Test the downloaded packages in a DAW before relying on them in a session.

To publish a prerelease, update the project version and add release notes under `docs/releases/v<version>.md`. Wait for the build on the exact main commit to pass, then push its matching `v<version>` tag. The [publication workflow](../.github/workflows/prerelease.yml) checks the package hashes and commit IDs before publishing the three tested downloads, corresponding source and checksums.

## Build on Windows

The included `win` preset targets Visual Studio 2026. The tested setup uses the **Desktop development with C++** workload, the Windows SDK, CMake 4.3 and PowerShell 7.

Clone the repository or download the source and open PowerShell in the project folder. Run the following commands from the repository root.

```powershell
cmake --preset win
cmake --build build/win --config Release
ctest --test-dir build/win -C Release --output-on-failure
```

The VST3 is in `build/win/SpatVerb_artefacts/Release/VST3/`.

## Build on macOS

Use Xcode command line tools and CMake 3.24 or newer. The following produces both architectures. The tests run on the architecture of the build machine.

```sh
cmake -S . -B build/ci -DCMAKE_BUILD_TYPE=Release \
  '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build build/ci --parallel 2
ctest --test-dir build/ci --output-on-failure
```

Look in `build/ci/SpatVerb_artefacts/Release/VST3/` and `build/ci/SpatVerbAU_artefacts/Release/AU/`. The GitHub build signs both bundles locally after compilation. That signature does not provide Developer ID authentication or notarization.

## Build on Linux

The following commands target Ubuntu 22.04 with GCC 12. Install CMake 3.24 or newer first. The virtual display lets the build tools and editor tests run on a headless machine.

```sh
sudo apt-get update
sudo apt-get install -y g++-12 pkg-config libasound2-dev libfontconfig1-dev libfreetype-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxrender-dev libgl1-mesa-dev xvfb xauth lilv-utils
cmake -S . -B build/ci -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc-12 -DCMAKE_CXX_COMPILER=g++-12
xvfb-run -a cmake --build build/ci --parallel 2
xvfb-run -a -s "-screen 0 1920x1200x24" ctest --test-dir build/ci --output-on-failure
```

The `VST3` and `LV2` directories are under `build/ci/SpatVerb_artefacts/Release/`.

## Third-party licenses

The [MIT License](../LICENSE) covers SpatVerb’s original code and documentation. The following dependencies retain their own terms.

| Component | License |
| --- | --- |
| [JUCE framework modules](https://github.com/juce-framework/JUCE/blob/c352e2489000ffeb9e397051377d75eef2efe641/LICENSE.md) | AGPLv3 or a [commercial JUCE license](https://juce.com/legal/juce-8-licence/) |
| [Steinberg VST3 SDK included with JUCE](https://github.com/juce-framework/JUCE/blob/c352e2489000ffeb9e397051377d75eef2efe641/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt) | MIT, copyright Steinberg Media Technologies GmbH |
| [Inter and Cascadia Mono](../plugin/fonts/README.md) | SIL Open Font License 1.1 |

The packaged VST3, AU and LV2 builds use the [GNU AGPLv3](licenses/AGPL-3.0.txt) option for the combined work. Keep the corresponding source available alongside the plugins. The headless DSP target runs without JUCE.

## Package a local build

From a clean checkout, run the command for your tested platform with Python 3.10 or newer. The packaging script uses the current Git commit for the source archive. Build from that commit and keep the build tree intact so the dependency notices are available. For macOS, follow the signing and verification steps in the workflow before packaging.

| Platform | Command |
| --- | --- |
| Windows preset | `python tools/package_plugins.py Windows-x64 --build build/win` |
| macOS | `python3 tools/package_plugins.py macOS-universal` |
| Linux | `python3 tools/package_plugins.py Linux-x86_64` |

The plugin ZIP, matching source ZIP and checksums are written to `build/packages/`. The source ZIP includes the checksum-verified JUCE archive. Keep the source ZIP with the binary when sharing it.

## Additional checks on Windows

The standard build includes the DSP and editor tests. The editor tests cover parameter gestures, navigation, project recall, presets, comparison slots and resizing. They also compare two running reverb tails sample by sample across navigation and an identical A/B switch.

To regenerate the editor captures, run the following commands after the Windows build. Open [the gallery](visual/gallery.html) locally to browse them.

```powershell
New-Item -ItemType Directory -Force results/v12 | Out-Null
build/win/Release/editor_check.exe results/v12
```

For a DSP-only build without JUCE or a DAW, use the headless preset.

```powershell
cmake --preset headless
cmake --build build/headless --config Release
ctest --test-dir build/headless -C Release --output-on-failure
```

### Offline renders and measurements

The report generator creates test signals, impulse responses, plots and benchmarks at 48 kHz. Build the headless targets first.

```powershell
python -m pip install numpy scipy soundfile
python tools/report.py
python tools/spatial_experiment.py
```

To supply your own audio, use mono little-endian float32 samples with enough trailing silence for the tail. The probe produces interleaved ACN/SN3D float32 output. The numeric arguments are sample rate, RT60, added pre-delay in milliseconds, reverb level in dB, channel count and block size.

```powershell
build/headless/Release/probe.exe input.raw output.raw 48000 1.8 0 -12 16 127
```

### Host checks

The REAPER automation check uses the locally built VST3, an isolated host configuration and a generated test tone. It measures direct gain and mute automation in both reverb models. It requires REAPER, Python, NumPy and SoundFile.

```powershell
pwsh -File tools/host.ps1 -WorkspaceOnly
```

The additional checks below use both builds and the generated listening material. Install EAR HOA, IEM BinauralDecoder and SPARTA ambiBIN for the corresponding host comparisons. The host script copies the REAPER scan cache into its test directory. The pluginval command requires `pluginval.exe` on your PATH.

```powershell
$vst = (Resolve-Path build/win/SpatVerb_artefacts/Release/VST3/SpatVerb.vst3).Path
pluginval.exe --strictness-level 10 --validate $vst
python tools/balanced.py
python tools/quality.py
build/headless/Release/checks.exe freeze
build/headless/Release/checks.exe extended
python tools/space.py
build/headless/Release/probe.exe space-profile | Set-Content results/v3/profile.csv -Encoding utf8NoBOM
pwsh -File tools/host.ps1
build/headless/Release/probe.exe profile | Set-Content results/v5/profile.csv -Encoding utf8NoBOM
pwsh -File tools/host.ps1 -FormatsOnly
python tools/check_ux.py
python tools/check_visual.py
```

Generated files under `build/` and `results/` stay local. The [format notes](formats.md) and [room model notes](acoustics.md) describe earlier tests and use the control names from those versions.
