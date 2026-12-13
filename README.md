# SpatVerb 0.12.1 · Instrument

[Browse the native editor](docs/visual/gallery.html) · [Windows VST3 bundle](results/SpatVerb-0.12.1-win64.zip) · [Single-file VST3](results/v12/SpatVerb.vst3) · [Listening and test guide](docs/workspaces.md)

Both workspaces and all floating panels now use the Instrument design with [embedded fonts](plugin/fonts/README.md). Each tab pairs its controls with a display that follows the current settings. The audio engine, automation mapping and defaults are unchanged from [0.11](results/SpatVerb-0.11.0-win64.zip).

**Acoustic** and **Creative** open on the same Decay controls. Choose **Room Simulation** with a mono input to position a source and listener. Use **Diffuse Field** with mono, stereo or Ambisonic input. Raise **Direct sound** from −∞ dB to add the original signal in either model. Direct sound, early reflections and late reverb have separate levels, mutes and temporary solos. Click an underlined name for help.

The output is Ambisonic. Connect a matching decoder before listening. Click the output format to check order, normalization, active channels and network size. The default is third-order ACN/SN3D.

[Offline UX prototype](docs/ux/index.html) · [Workspace architecture](docs/ux/README.md) · [Parameter inventory](docs/ux/inventory.md)

### 0.12a visual design study

[Compare Studio, Spatial and Instrument](docs/visual/index.html) on the same Acoustic → Decay screen. Press **1**, **2** or **3** to switch designs while keeping your edits. [Review notes and exports](docs/visual/README.md)

### New in 0.11

Shift-drag a dial or slider for fine adjustments. Double-click its track to restore the default, or click the number to type a value. The five gain faders have a 0 dB mark and more travel around normal mixing levels. The two peak meters show the highest sample across the active input and output channels. The host saves the window size for each instance.

[Interaction guide](docs/workspaces.md#editing-controls) · [Compact editor](results/v11/small.png) · [Peak meters](results/v11/meters.png)

## Previous listening tests

The following guides describe their original versions. Some names and controls have changed.

[Headphone comparison](results/v9/listen.html) · [Formats and tests](docs/formats.md) · [Return controls](results/v9/formats.png) · [ACN pin map](results/v9/channels.csv)

**Return → Output order** now supports orders 1–5 for mono, stereo and matching Ambisonic input. Third order remains the default. Select **Stereo pair** under **Input** to preserve both sides of a stereo send. The output is Ambisonic and needs a matching decoder.

[Headphone comparison](results/v8/listen.html) · [Room model and measurements](docs/acoustics.md) · [Room controls](results/v8/room.png) · [Surface controls](results/v8/surfaces.png)

Select **Room Send** or **Room Insert** on the **Room** tab, then set **Late decay** to **From room**. Change the dimensions in **Positions** and choose a material for each wall, floor and ceiling in **Surfaces**. The low, mid and high decay targets update as you edit. Choose **Manual** (the default) to set the tail independently.

[Spatial listening room](results/v7/listen.html) · [Evolve controls and measurements](docs/evolution.md) · [Editor preview](results/v7/evolve.png)

The **Evolve** tab adds independent upper and lower decay, frequency-selective expansion and horizontal sway. The initial settings preserve the 0.6.0 sound. The new controls affect the late network only.

[Headphone comparison](results/v6/listen.html) · [Controls, build and measurements](docs/onset.md)

**Decay** adds Buildup, Texture / grain and Delay modulation. All three start at zero. Suspended Field uses the new controls. The browser audition works independently of the installed module.

Balanced FIR is the only diffuser. On **Decay**, leave **Diffusion** at **100%** and use **High decay ratio 0.42** for the new default (D) or **0.65** for the brighter version (B).

[Diffuser design and verification](docs/diffusion.md)

The default **Shared return** remains wet only. For a positioned mono source, open **Room** and choose **Room Send** to add reflections or **Room Insert** to blend the encoded direct sound. Adjust geometry in **Positions** and absorption in **Surfaces**. Ambisonic input bypasses the room model.

- [Room studies for headphones](results/v5/listen.html) and [room controls and tests](docs/room.md)

Open **Space** for envelopment, directional bias, vertical distribution, upper and lower high-frequency colour and wet rotation. **Reset space** restores the original field without clearing the reverb. Existing diffusion, decay and network settings are preserved.

- [0.3 listening room](results/v3/listen.html) and [spatial controls and tests](docs/space.md)

The default is a mono send on channel 1, a 32-line feedback network and third-order ACN/SN3D output. Select a stereo average explicitly or enable Ambisonic input override for a matching 4-, 9-, 16-, 25- or 36-channel field. Check the input pins first. Controls include onset diffusion, low and high decay ratios, movement, 16/32/64 lines, extended decay and freeze.

- [Routing and first audition](docs/routing.md)
- [0.2 measurements and limitations](docs/v2.md) and [0.1 baseline](docs/validation.md)
- [Project direction](docs/project-direction.md)
- [0.2 listening room and measurements](results/v2/listen.html) and [baseline validation](results/report.html) after generation

## Build with PowerShell 7

Run from the project root. Use CMake 4.3 and Visual Studio 2026 with Desktop C++ and Windows SDK. No plugin installation or DAW is required for headless use.

~~~powershell
cmake --preset headless
cmake --build build/headless --config Release
ctest --test-dir build/headless -C Release --output-on-failure
python -m pip install numpy==2.5.2 scipy==1.18.1
python tools/report.py
python tools/spatial_experiment.py
~~~

The report script runs the offline probe at 48 kHz, creates an original synthetic plucked/percussive phrase, pulses, noise, channel tests, impulse responses and plots, then benchmarks the core. For your own files use mono little-endian float32 samples, including tail silence. Output is interleaved ACN/SN3D float32. Arguments after filenames are rate, RT60, added pre-delay in ms, wet dB, width and block size.

~~~powershell
build/headless/Release/probe.exe input.raw output.raw 48000 1.8 0 -12 16 127
~~~

Build the VST3 and the same headless programs together with these commands.

~~~powershell
cmake --preset win
cmake --build build/win --config Release
ctest --test-dir build/win -C Release --output-on-failure
python tools/report.py build/win/Release/probe.exe
python tools/spatial_experiment.py
~~~

First configure fetches the checksum-pinned JUCE archive. For an offline lab, copy the verified archive to build/JUCE.zip first. The current machine already has it. Use forward slashes in the CMake override.

~~~powershell
$archive=(Resolve-Path build/JUCE.zip).Path.Replace('\','/')
cmake --preset win "-DJUCE_URL=$archive"
~~~

For host validation install REAPER, EAR HOA, IEM BinauralDecoder and SPARTA ambiBIN. The script creates an isolated REAPER configuration in build, copies the local plugin scan cache and SPARTA decoder there if available, and generates and renders fresh projects. Allow time for a first scan. An absent suite skips its test. The 0.3 and 0.4 listening pages require IEM. See results/v10/rooms/host.json and results/v10/host.json for coverage. Supply your own pluginval executable on PATH. Run both builds and the original report and orbit generators first.

~~~powershell
$vst=(Resolve-Path build/win/SpatVerb_artefacts/Release/VST3/SpatVerb.vst3).Path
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
pwsh -File tools/host.ps1 -WorkspaceOnly
python tools/check_ux.py
~~~

## Install locally

Close the host before replacing plugin files. **If upgrading**, back up SpatVerb.vst3 outside all plugin search paths. Replace an existing single file with the single-file VST3, or a bundle with the unzipped bundle. Keep just one copy in the search paths. REAPER can prefer the old copy when both are present. Rescan VST3 and check for the amber Decay dial and three-band display. The following commands are for a fresh per-user install.

~~~powershell
$dir=Join-Path $env:LOCALAPPDATA 'Programs/Common/VST3'
$dest=Join-Path $dir 'SpatVerb.vst3'
if(Test-Path -LiteralPath $dest){throw "Already installed at $dest"}
New-Item -ItemType Directory -Force -Path $dir | Out-Null
Copy-Item -Recurse -LiteralPath build/win/SpatVerb_artefacts/Release/VST3/SpatVerb.vst3 -Destination $dest
~~~

To uninstall only this local copy, close the host and run the following command, then rescan. If using the development path instead, remove it from REAPER's search paths.

~~~powershell
Remove-Item -LiteralPath "$env:LOCALAPPDATA/Programs/Common/VST3/SpatVerb.vst3" -Recurse
~~~

No permanent project licence has been selected. No third-party recordings are included. Review JUCE, the included SDK and all distribution terms before releasing anything.
