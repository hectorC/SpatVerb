> Historical notes for v0.7. For the current percentage control and timing, see [Expansion](workspaces.md#expansion).

# SpatVerb 0.7 · Evolve

[Headphone listening room](../results/v7/listen.html) · [Editor example](../results/v7/evolve.png) · [Field measurements](../results/v7/field.json) · [CPU timings](../results/v7/profile.csv)

## First listen

Choose **Motion → Rising arc** with piano or percussion. The first late arrivals lean down and right, then widen and linger above. Compare **Vertical decay** on the last notes. Press **Start blind test** to conceal the settings and the map. One take repeats. Vertical localization depends on the decoder, headphones and listener.

The map shows wet energy before headphone decoding. Horizontal position runs from rear through left, front, right and back to rear. Height runs from floor to ceiling. Each 100 ms window has its own 24 dB scale relative to the strongest beam. Compare the shape of the field, since absolute levels are hidden. The player uses the same five synthetic sources as 0.6. Each clip has the same dry signal and a wet RMS of 0.016. Percussion, piano, speech and bowed strings use 2.4 s mid decay. Drone uses 6 s. For exact settings see [the render script](../tools/evolve.py).

## Controls

| Evolve | Effect |
| --- | --- |
| Upper and lower decay ratios | Multiply the base decay independently from 0.25× to 2×. At 2.4 s, ratios of 1.60 and 0.55 target 3.84 and 1.32 seconds for the respective mid bands. The readout follows Extended decay. Each band is limited to 0.15–80 s. |
| Expansion | 0 leaves the field alone. Higher values focus each new sound at the specified angles and let it spread. The time describes 20 dB of additional attenuation in the focused feedback path. |
| Start azimuth and elevation | Set the direction of the focused component. Positive is left and up. The reference frame precedes Space rotation. These controls become available when Expansion is positive. |
| Focus lows / highs | At zero all bands start together. Negative favours a focused low end, positive focuses treble. The other band starts more diffuse. The split is around 1.5 kHz. |
| Sway width and rate | Turn the late field left and right by up to the selected angle. Width zero disables motion. Rate sets cycles per second. Sway is easier to hear with an asymmetric field. |
| Reset evolution | Restore both ratios to 1 and switch off expansion and sway. Space settings remain independent. |

To recreate **Rising arc**, use upper 1.60, lower 0.55, expansion 1.10 s, azimuth −55°, elevation −30°, neutral focus tone, sway 75° and rate 0.12 Hz. Use 32 lines, 100% diffusion, high decay ratio 0.42, movement 15% and the neutral Space settings. The three Decay presets leave Evolve intact.

## Implementation

The late network runs once at equal vertical ratios with expansion off. Unequal ratios add a phase-aligned network with independent feedback gains. The two outputs blend using complementary cubic elevation masks in N3D. When the second network comes online it inherits the primary network's filter state and reads its older samples until its own delay lines have filled. The audio callback does not copy whole delay buffers. Finite Ambisonic order means the two regions overlap, particularly at first order. Independent settings describe network times, not perfectly isolated measured hemisphere RT60s.

Expansion runs a shorter coherent version of the network, subtracts its selected band from the main field and re-encodes that component's W signal at the starting angle. Energy distribution and perceived level can vary with the source. This is a creative spatial effect, including on HOA input. It cannot recover original object positions. Sway applies a sinusoidal yaw to the late network. The HOA directional onset, geometric reflections and direct branch bypass Evolve. The existing Space processing still shapes the complete wet signal. Freeze stops sway and suspends feedback loss. Auxiliary banks are preallocated and stop processing when their fades to neutral finish.

## Checks and limits

- Headless and Windows Release CTest passed for first and third order, including timing, directional contrast, clearing, automation, state recall and freeze. The neutral response matched the archived 0.6.0 probe exactly on mono and 16-channel input. The combined trial was invariant between 127- and 1024-sample blocks.
- [REAPER 7.86](../results/v7/host.json) passed neutral, onset and evolution comparisons. The latter used 2× and 0.25×, 0.8 s expansion, left 90°, low focus, 60° sway at 0.10 Hz. The first sample was 912 at 48 kHz and maximum sample error was below 6e-8 after 24-bit export. [Pluginval](../results/v7/pluginval.txt) passed strictness 10. Local Windows x64, MSVC 19.51.36260.0, CMake 4.3.1 and the existing JUCE 8 pin.
- The impulse study measures upper minus lower power at ±65° averaged across twelve azimuths, then aimed versus opposite beam power, in dB. The windows cover 19–100 ms, 0.85–1.30 s and 1.75–2.35 s. In the middle window, the vertical pair gave +12.75 and −13.07 dB. Slow expansion retained 6.31 dB of focus there and 0.96 dB in the final window. These are pre-decoder results.
- The fully active 32-line DSP at 48 kHz with 128 frames took 0.227 ms mono and 0.348 ms HOA per block at the 99th percentile for one instance. Eight sequential instances exceeded the 2.67 ms buffer budget, reaching 2.81 ms mono and 4.46 ms HOA. Use a shared return when possible. Host, decoder and real loudspeaker playback costs are separate.
- The supplied material uses IEM BinauralDecoder 0.6.6. Subjective listening approval and loudspeaker validation remain open. A 7.1.4 room has no discrete lower layer.

## Reproduce

Build both targets from the README. Follow the [0.6 source preparation](onset.md) for the Windows speech clip and dependencies. The current host check creates a fresh isolated project. The historical baseline comparison is optional and runs when build/v7/probe060.exe is available.

~~~powershell
$log = pwsh -File tools/host.ps1 -OnsetOnly
if ($LASTEXITCODE) { throw "Host check failed" }
python tools/evolve.py
python tools/evolve.py $log[0]
python tools/onset_listen.py --evolve
build/headless/Release/probe.exe evolve-profile | Set-Content results/v7/profile.csv
build/win/Release/editor_check.exe results/v7/evolve.png evolve
~~~

The final arguments to the headless probe can include `--evolve 1.6 .55 1.1 -55 -30 0 75 .12` after any onset arguments. These follow the eight controls in tab order. The raw 16-channel file in build/v7 requires an Ambisonic decoder.
