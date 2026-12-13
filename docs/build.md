# Build and install SpatVerb

The Windows build produces a 64-bit VST3 effect. The plugin runs in a host that supports multichannel tracks and Ambisonic output. See the [user guide](workspaces.md) for monitoring and routing.

## Build on Windows

The included `win` preset targets Visual Studio 2026. The tested setup uses the **Desktop development with C++** workload, the Windows SDK, CMake 4.3 and PowerShell 7.

Clone the repository or download the source and open PowerShell in the project folder. Run the following commands from the repository root.

```powershell
cmake --preset win
cmake --build build/win --config Release
ctest --test-dir build/win -C Release --output-on-failure
```

The first configure downloads the pinned JUCE archive and verifies its checksum. The build embeds the [editor fonts](../plugin/fonts/README.md). You do not need to install them separately.

For offline configuration, save the archive specified by `JUCE_URL` in [CMakeLists.txt](../CMakeLists.txt) as `build/JUCE.zip`. Replace the first command above with the following two lines.

```powershell
$archive = (Resolve-Path build/JUCE.zip).Path.Replace('\', '/')
cmake --preset win "-DJUCE_URL=$archive"
```

## Install the plugin

1. Close the host. Locate the **SpatVerb.vst3** folder under `build/win/SpatVerb_artefacts/Release/VST3/`.
2. Copy that entire folder into `%LOCALAPPDATA%\Programs\Common\VST3\` for your account or `C:\Program Files\Common Files\VST3\` for all users. The second location may require administrator access.
3. Open your host, rescan VST3 effects and search for **SpatVerb**. In REAPER, check that the destination is in the VST scan paths.

If you already have an earlier build, move it outside the host’s scan paths before installing the new one. Keep only one copy of SpatVerb in the scan paths. This applies to both single-file and folder-based installations.

[Set up your first listening test](../README.md#first-listen-in-reaper)

## Third-party licenses

The [MIT License](../LICENSE) covers SpatVerb’s original code and documentation. The following dependencies retain their own terms.

| Component | License |
| --- | --- |
| [JUCE framework modules](https://github.com/juce-framework/JUCE/blob/c352e2489000ffeb9e397051377d75eef2efe641/LICENSE.md) | AGPLv3 or a [commercial JUCE license](https://juce.com/legal/juce-8-licence/) |
| [Steinberg VST3 SDK included with JUCE](https://github.com/juce-framework/JUCE/blob/c352e2489000ffeb9e397051377d75eef2efe641/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt) | MIT, copyright Steinberg Media Technologies GmbH |
| [Inter and Cascadia Mono](../plugin/fonts/README.md) | SIL Open Font License 1.1 |

The VST3 build links the JUCE modules. When distributing that build, follow the applicable JUCE terms and include the relevant dependency notices. The headless DSP build runs without JUCE.

## Developer checks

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
