# SpatVerb 0.8 · Room decay and materials

[Headphone comparison](../results/v8/listen.html) · [Room](../results/v8/room.png) · [Surfaces](../results/v8/surfaces.png)

## First audition

Use headphones. Choose **Room size** and percussion, then **Materials** and speech. Turn on **Add dry signal** for dialogue. **Early and late** isolates the two components of the room with curtains. **Manual control** lets you compare two different rooms with the same manual decay against the large room with automatic decay. During a blind test, the player conceals the names and decay targets and repeats one take. Press 1–4 to change takes while playing.

All 50 clips use third-order ACN/SN3D, 48 kHz and IEM BinauralDecoder. Each wet clip has the same RMS, including its tail. This makes changes in tone and timing easier to hear. It also removes the level differences you will hear in the plugin. The optional dry signal is a centred mono reference. [Render levels](../results/v8/levels.json) include the fixed 6× gain applied before decoding.

## In the plugin

1. Use a mono source and select **Room → Room Send** for wet only. **Room Insert** adds the encoded direct signal when **Insert wet** is below 100%. **Shared return** and **Ambisonic input** bypass the room model.
2. Set **Late decay → From room**. The readout shows low, mid and high RT60 targets in seconds. The header shows the mid target. The space and evolution controls still work, so upper and lower decay ratios can change the final sound.
3. Set dimensions in **Positions**. Source and listener coordinates are percentages of the box. Changing a dimension moves the corresponding points in metres. Check the distance and first arrival at the bottom. Moving a source within a fixed room changes reflection timing and direction while the decay targets stay fixed.
4. In **Surfaces**, choose Concrete, Glass, Wood, Plaster, Carpet, Curtain or Acoustic panel for each face. The three percentages represent absorbed energy from low to high frequencies. The profiles are illustrative design choices. Real materials vary with thickness, mounting and frequency.
5. **Custom** restores the individual broadband slider. At 100% the surface contributes no reflections. Six fully absorbing surfaces suppress the linked wet return, including directional memory. The direct branch in Insert remains available. **High loss per hit** adds treble damping across the room. The Reflective, Mixed and Absorbent buttons reset all six menus to Custom and set the sliders and high loss together.

**Manual** is the default. In this mode the materials shape early reflections and the Decay page controls the tail. From room temporarily takes over RT60, low and high ratios, extended decay, pre-delay and buildup. Switching back restores the manual settings. The existing [room guide](room.md) covers routing and the original reflection model.

## How the estimate works

For each of three bands the engine takes the area-weighted mean reflected energy fraction R across all six surfaces. The Eyring estimate in seconds is **0.161 V / (−S ln R)**, with volume V in cubic metres and total area S in square metres. See [Neubauer and Kostek on reverberation time](https://acoustics.ippt.gov.pl/index.php/aa/article/download/398/329/0#page=4) and [Room Acoustics, sixth edition](https://ndl.ethernet.edu.et/bitstream/123456789/38554/1/87.pdf#page=155). The model assumes diffuse late energy. It cannot predict individual room resonances or the precise decay of a particular building.

SpatVerb bounds each target to 0.15–20 s. Each image path uses the square root of the reflected energy for every hit. The high band also loses pressure per hit and with distance. The late estimate applies those extra losses over a mean flight of 4V/S metres. A filtered send approximates two reflections and reduces excitation in large rooms. User wet and branch gains remain independent.

The earliest available first-order image sets a timing reference relative to the direct path. The network already takes about 19 ms to respond. The model adds enough delay to aim for half a mean flight beyond the first reflection, with zero as the minimum added delay. Buildup spans a further mean flight. This timing and level model is a design approximation. The early paths remain discrete and the late response comes from the feedback network.

## Measurements

These [impulse tests](../results/v8/rooms.json) use a 2 m source distance, both points 1.5 m above the floor, up to second-order images, 8% extra high loss, 32 lines and neutral evolution. The three room sizes use 14% Custom absorption. The three material examples use the medium room. The reflective example has a glass front, wooden floor and four plaster surfaces. Curtains replace the side walls. The treated example uses four panels, glass and carpet.

| Room | Mid target | Measured 125 Hz | Measured 1 kHz | Measured 8 kHz |
|---|---:|---:|---:|---:|
| 6 × 5 × 3 m | 0.76 s | 0.74 s | 0.72 s | 0.41 s |
| 12 × 9 × 5 m | 1.35 s | 1.37 s | 1.27 s | 0.69 s |
| 24 × 18 × 10 m | 2.71 s | 2.68 s | 2.50 s | 1.26 s |
| Reflective | 2.70 s | 1.85 s | 2.31 s | 0.95 s |
| Side curtains | 0.88 s | 1.33 s | 0.87 s | 0.48 s |
| Treated | 0.23 s | 0.50 s | 0.26 s | 0.17 s |

The estimates above come from an octave-band fit between −10 and −30 dB on the backward-integrated energy of the order-weighted 16-channel return before binaural decoding. The feedback filters overlap, and the early energy affects the fit. With manual decay set to 1.80 s the small and large rooms measured 1.702 and 1.703 s at 1 kHz. With curtains the first reflection arrived at 4.67 ms and the late return began at 19 ms. Before level matching, the isolated branches summed to the combined render within 1e−6.

## Checks and limits

- Headless and Windows Release CTest cover geometry, material weighting, automation, freeze, full absorption, direct sound, Ambisonic bypass and editor recall. Both manual size examples also agreed with the archived 0.7 probe within 1e−6.
- [REAPER renders](../results/v8/host.json) for neutral, onset, evolution and linked materials matched the standalone probe within 6.1e−8 per sample. [Pluginval](../results/v8/pluginval.txt) passed strictness 10.
- In the [local benchmark](../results/v8/profile.csv), one 32-line instance with third-order images took 0.35 ms at the 99th percentile for a 128-frame block at 48 kHz. Some eight-instance runs exceeded the 2.67 ms budget. Host and decoder costs are separate.
- Physical loudspeaker playback and subjective approval remain open.

## Reproduce

Build both configurations from the README. Prepare the speech clip and dependencies as in the [onset guide](onset.md). The optional comparison uses build/v8/probe070.exe when present. The REAPER check uses a separate configuration and the local VST3 build.

~~~powershell
$log = pwsh -File tools/host.ps1 -OnsetOnly
if ($LASTEXITCODE) { throw "Host check failed" }
python tools/acoustics.py
python tools/acoustics.py $log[0]
python tools/onset_listen.py --rooms
build/headless/Release/probe.exe room-profile | Set-Content results/v8/profile.csv
build/win/Release/editor_check.exe results/v8/surfaces.png surfaces
build/win/Release/editor_check.exe results/v8/room.png
~~~

The probe accepts a trailing <code>--materials 1 4 2 6 6 3 4</code> after the room arguments. The first value enables From room. The rest select rear, front, right, left, floor and ceiling in menu order starting at zero for Custom. Decode any raw Ambisonic files before monitoring.
