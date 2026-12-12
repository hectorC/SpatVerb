# SpatVerb 0.9 · Ambisonic orders and stereo input

[Headphone comparison](../results/v9/listen.html) · [Return controls](../results/v9/formats.png) · [Channel map](../results/v9/channels.csv)

## First audition

The offline player includes 45 clips rendered in REAPER through the Windows VST3 and IEM BinauralDecoder. Every comparison uses a 64-line network and ACN/SN3D at 48 kHz. The decoder order follows each take. Clips are matched by wet RMS over their full duration. The [unmatched levels](../results/v9/levels.json) show how the gain changes before matching. The optional dry signal is a centred mono reference.

- **Room reflections** compares orders 1, 3 and 5. Try percussion with the dry signal off. Listen for the apparent position of the reflections from a mono source above and left of the listener. The room sets the decay.
- **Moving Ambisonics** compares orders 2, 3 and 4. Try bowed strings. An encoded source turns left from the front, making a full circuit every four seconds while changing elevation. Spatial input onset is 90%.
- **Stereo input** compares Channel 1, the mono sum and Stereo pair at third order. A dry signal pans between the two inputs. Listen for dips in the left-only take and for shifts of the apparent direction with the pair.

The channel strip identifies the active ACN range before decoding. Blind mode hides this strip and includes one repeated take.

## Routing in REAPER

Leave the default at **third order** for a 16-channel return. Use a dedicated 36-channel return to try all five orders without reconfiguring the track. Turn off the parent send for raw Ambisonic audio. Check the FX pin matrix after replacing an older version. Select the same order and normalization in SpatVerb and the next plugin. Route only the active channels into the Scene. Follow the [EAR setup guide](routing.md) for monitoring.

| Output order | Active track channels | ACN indices | Minimum network |
|---|---|---|---|
| 1 | 1–4 | 0–3 | 16 lines |
| 2 | 1–9 | 0–8 | 16 lines |
| 3 | 1–16 | 0–15 | 16 lines |
| 4 | 1–25 | 0–24 | 32 lines |
| 5 | 1–36 | 0–35 | 64 lines |

**Return → Output order** controls the active channel count. The plugin keeps 36 input and output pins available in REAPER because negotiation otherwise reduced our 36-channel test to 16 pins. Unused plugin outputs are zero. The editor cannot check the host's downstream routing or track width. On a smaller negotiated Ambisonic bus in another host, the active order cannot exceed the bus. Check the output count in the header. Run **ACN test** at low monitor gain to check one coefficient at a time.

**Network** stores your preferred size. When the order needs more lines, SpatVerb raises the size automatically and displays the minimum beside the selector. Returning to a lower order restores your preference. Release Freeze before changing topology. As with the earlier network switch, the banks crossfade over 250 ms. Choose the order before a take so the decoder and routing can be set to match.

### Input choices

- **Channel 1** takes one mono channel. Use this for duplicated mono and the existing positioned room modes.
- **(L + R) / 2** makes a mono sum. Opposite polarities cancel. Both mono choices work with Room Send and Room Insert.
- **Stereo pair** treats pins 1 and 2 as two virtual sources, 30° left and right. Each signal is scaled by 1/√2 before encoding. This is a stereo input to an Ambisonic return. Monitor through a decoder. Check both input pins.
- **Ambisonic input override** takes precedence over the Input menu. Supply the same ACN order and normalization as the output. The stereo pair and the Ambisonic input both bypass the single-source room model. **Spatial input onset** preserves some of the arriving direction before the diffuse tail takes over. A host bus with too few input channels for either setting mutes that input and shows a warning.

The feedback network uses a signed Hadamard transform with zero padding and an order-dependent gain. This maintains enough independent observations for the active channels. First-order diffuse output is about 6 dB higher than in 0.8 at the same wet gain. Check levels when switching orders. Third order retains the previous network scaling. Older host automation of the output order and input choice can select different entries because the menus have expanded.

## Verification

- [Isolated REAPER 7.86 tests](../results/v9/host.json) exercised 36 mapped pins, with separate impulses on each input. All five orders agreed with the standalone engine to within 6e−8 per sample after export. Adding EAR HOA with the corresponding pack value left the rendered channels unchanged. Inactive pins were silent. The late impulse responses had measured ranks of 4, 9, 16, 25 and 36. Switching the standalone block size between 127 and 1024 frames gave identical samples.
- The encoded direct response along six directions agreed with an independent SciPy spherical harmonic calculation within 7e−7. The opposite-polarity stereo test gave a silent mono sum and a nonzero pair matching the independent encoding within 6e−8. [Third-order regression checks](../results/v9/regression.json) also covered buildup, evolution and room decay on a 16-channel track.
- Headless and Windows Release CTest and [pluginval strictness 10](../results/v9/pluginval.txt) passed. The [local timing run](../results/v9/profile.csv) measured 0.49 ms at the 99th percentile for third-order Ambisonic input and 0.75 ms for fifth order, per 128 frames at 48 kHz. The buffer budget is 2.67 ms. This measures one instance of the core and excludes the DAW and decoder.
- These tests cover EAR HOA pass-through and IEM binaural decoding. Full Scene playback, physical loudspeakers and other hosts remain unverified. Dedicated speaker outputs and orders 6–7 are outside this preview.

## Reproduce

Build both configurations from the README. Prepare the speech clip and dependencies in the [onset guide](onset.md). The host script creates an isolated project with the local VST3, IEM BinauralDecoder and EAR HOA when available. The full test generates large intermediate files. Avoid direct monitoring of the raw channels.

~~~powershell
pwsh -File tools/host.ps1 -FormatsOnly
pwsh -File tools/host.ps1 -OnsetOnly
python tools/onset_listen.py --formats
build/headless/Release/probe.exe format-profile | Set-Content results/v9/profile.csv
build/win/Release/editor_check.exe results/v9/formats.png formats
~~~

The standalone probe accepts 4, 9, 16, 25 or 36 as the channel count. For Ambisonic input use interleaved ACN/SN3D samples at the selected width.
