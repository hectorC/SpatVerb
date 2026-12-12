# SpatVerb 0.6 preview

[Headphone test](../results/v6/listen.html) · [Impulse measurements](../results/v6/metrics.json) · [Host check](../results/v6/host.json) · [Processor timing](../results/v6/profile.csv)

## Audition

Use headphones at a conservative level. Click **Start blind test** for three randomly ordered settings plus one hidden repeat. Listen wet first. Enable the same dry signal on each take, then reveal the choices. Switching takes keeps the play position. The buttons 1–4 are also keyboard shortcuts. No listening data is sent or recorded.

| Decay control | Examples | What to listen for |
|---|---|---|
| Buildup | 130 and 440 ms | A swell following each attack. Listen for separate echoes in speech or percussion. |
| Texture / grain | 55 and 100% | Groups of discrete reflections. Listen for unwanted flutter on short hits. |
| Delay modulation | 20 and 85% | Pitch stability on sustained piano, bowed strings and the drone. Listen for a loss of treble. |
| Combined | 210 ms, 32%, 18% | Check the three changes together against the reference and short rise. |

All controls at zero restore the 0.5.1 baseline. Use 32 lines, 100% Balanced FIR diffusion, high ratio 0.42 and 15% Movement. Decay is 2.4 s, or 6 s for the drone. The Suspended Field preset also uses the combined values with its own much longer decay, network and tone. Movement continues to rotate feedback pairs without changing delays.

## Design

- **Buildup** staggers injection into the network across 0–500 ms with more arrivals near the end. It applies to each input sample. A 55 ms crossfade changes the timing without continuously sliding the taps. The setting describes the range of injection times. The measured peak also depends on the line lengths, damping and input.
- **Texture** blends those arrivals with four groups of reflections around 35, 86, 159 and 236 ms, with small offsets and further spacing when buildup is positive. High settings can change perceived onset. The shared excitation history carries both mono and transformed Ambisonic samples. Direct sound, geometric room reflections and HOA directional onset bypass this stage.
- **Delay modulation** shortens the feedback read on alternate lines by up to 1.5 ms at 100%. Independent slow sine trajectories use four-point Lagrange interpolation. The first pass retains its original delay. Freeze ramps modulation and injection to zero. Very long decays, abrupt depth automation and audible pitch changes still need listening evaluation. Interpolation can darken the upper tail.
- **Gain and timing**. In a 48 kHz impulse test, the strongest 20 ms window had its centre at 70 ms for the reference, 150 ms at 130 ms buildup and 470 ms at 440 ms. Buildup and texture alone changed total field energy by less than 0.03 dB. Modulation reduced it by about 0.4–0.5 dB. The player matches wet RMS over each whole excerpt to 0.016. The signals in build/v6 are unadjusted IEM decoder renders with a common 6× input gain. The listening page uses 16-bit FLAC and a final 100 ms fade. The dry mono signal is centred for headphone comparison.

## Verification

Release x64, MSVC 19.51.36260.0, CMake 4.3.1 and the existing pinned JUCE 8 checkout. Headless and Windows CTest, editor state recall and pluginval strictness 10 passed. New tests cover freeze, silent reset, changing controls, delayed input and onset at 44.1, 48 and 96 kHz. The reference at 48 kHz matched the archived 0.5.1 probe sample for sample with mono and 16-channel inputs. The combined setting matched across 127- and 1024-frame blocks. The isolated REAPER 7.86 checks at the defaults and three control midpoints gave peak sample errors below 6e-8 against the probe, with first arrival at sample 912 in both.

At 48 kHz, 128 frames, the combined 32-line single-instance core took 0.171 ms mono and 0.365 ms HOA at the 99th percentile. Eight sequential 64-line HOA instances took 3.46 ms, beyond the 2.67 ms budget. Avoid relying on that configuration. Timing excludes host and decoder. The IEM BinauralDecoder 0.6.6 audition uses synthesized material. Real recordings, loudspeaker monitoring and subjective quality remain unverified.

## Reproduce locally

Build both targets from the README and generate the basic report and orbit fixtures first. Run in PowerShell 7 with REAPER and IEM installed. The host script prints its isolated lab path. The commands below use the first line. Use --resume after an interrupted render only if inputs and settings are unchanged.

~~~powershell
python -m pip install soundfile==0.14.0
python tools/onset.py
build/headless/Release/probe.exe onset-profile | Set-Content results/v6/profile.csv
$log = pwsh -File tools/host.ps1 -OnsetOnly
if ($LASTEXITCODE) {throw "Host comparison failed"}
$voice = New-Object -ComObject SAPI.SpVoice
$voice.Voice = $voice.GetVoices("Name=Microsoft Zira Desktop").Item(0)
$stream = New-Object -ComObject SAPI.SpFileStream
$stream.Format.Type = 22
$stream.Open("$pwd\build\v6\voice.wav",3,$false)
$voice.AudioOutputStream = $stream
$voice.Rate = -1
$voice.Speak("Six soft footsteps crossed the station. Then, the last train disappeared.")
$stream.Close()
python tools/onset.py $log[0]
python tools/onset_listen.py
~~~

The voice can also be supplied as a mono WAV up to 6.8 seconds. Probe renders accept a trailing <code>--onset 210 .32 .18</code> with milliseconds followed by two fractions. Do not monitor raw 16-channel files directly.
