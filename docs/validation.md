# SpatVerb 0.1.0 engineering handback

## Milestone 0 · routing

The Windows x64 VST3 is built. CMakeLists.txt, CMakePresets.json, plugin/Processor.cpp, spatial/Field.h and tools/fixture.lua, host.ps1 and compare.py cover the build, processor, gated test, REAPER fixture and comparisons. The plugin exposes matching first- and third-order buses and allows mono input. We verified a 16-pin REAPER track with both 4 and 16 active output channels. The plugin writes zeros above the chosen order after the short output ramp. Native mono-to-K negotiation and a native four-pin bus still need individual host tests.

**Passed** · pluginval 1.0.4 strictness 5, including editor creation and state. REAPER 7.86 x64 scanned, saved, reopened and rendered fresh projects. Output pins 1–16 mapped in sequence. Mono source input pin 1 was connected. Other inputs varied with host configuration. First order with 60 ms extra delay appeared at sample 3792, third order at 912. Peak full-scale difference against the engine was below 6e−8 in 24-bit renders. Unused outputs were silent. EAR HOA inserted after the return produced identical samples. Separate 4- and 16-channel ID sweeps through EAR HOA with SpatVerb bypassed differed by less than 1e−8. The [EBU pack definitions](https://github.com/ebu/ebu_adm_renderer/blob/master/ear/fileio/adm/data/2094_common_definitions.xml) identify the SN3D packs. Fixture saving uses the [REAPER API](https://www.reaper.fm/sdk/reascript/reascripthelp.html#Main_SaveProjectEx).

**Observed limitation** · SPARTA ambiBIN 1.6.3 was silent in a full-speed cold render. Slower rendering alone missed the first attack. The successful isolated render used RENDER_1X 2 with two seconds of lead-in. This is an observed workaround, not a diagnosed cause. IEM BinauralDecoder 0.6.6 and SPARTA both produced distinct left and right channels with the first attack present in the final tests. [Host measurements](../results/host.json) and [pin log](../results/fixture.log).

**Open** · verify a moving EAR Object, active Scene programme and end-to-end EAR Monitoring, including listener rotation. The test only covers the EAR HOA stage. No physical playback or manual UI, automation, undo or clean-account approval. Next, test the documented routing on the intended session and speaker rig.

## Milestone 1 · deterministic return

core/Mix.h, acoustic/Return.h, tests/checks.cpp, tools/probe.cpp and tools/report.py implement the DSP, tests and [validation report](../results/report.html). Static 16-line signed Hadamard feedback and independent signed observation rows. Seed 1511501825, static16-v1, state schema 1. Direct path absent. Predelay tap changes crossfade. Decay and gain are smoothed. Input mute preserves stored energy. Host reset clears it. No buffering latency. Tail estimates include musical delay. Test and clear requests are transient. Room buttons change only decay and pre-delay.

**Passed** · Release CTest in both configurations. Tests cover transforms, reference directions, normalization, no early leakage, clear, nonfinite input and stress. At 48 kHz, measured broadband T30 estimates were 0.502, 0.998, 2.000 and 5.000 s. Neutral octave gates passed. Static 127- and 2048-frame renders nulled exactly. For 48 kHz / 128 frames, serial core p99 was 0.0103, 0.0472 and 0.1199 ms for 1, 4 and 8 instances on an Intel Core i9-14900HX. The single-instance worst block was 0.0207 ms. This excludes the wrapper, DAW and decoders. See [benchmark](../results/cpu.csv). A 30-minute dropout test remains open.

**Sound quality** · sparse attacks, especially the first 100 ms. Baseline has flat decay, no input diffusion, modulation, adjustable buildup, freeze, early simulation or directional colour. Gain is uncalibrated across RT settings. The two presets are sketches. No dialogue, real piano, blind panel, measured room or industry reference comparison has been approved. Do not infer professional listening quality from the decay fits.

## Early experiments

tools/spatial_experiment.py runs two offline comparisons. A fixed 150-tap sparse input FIR over 25 ms raised the normalized density in the stereo 100–120 ms window from 0.453 to 0.998. This single window cannot determine colour or preference. The [listening page](../results/listen.html) includes shuffled level-matched stereo comparisons. Test with dry voice, percussion and held piano before choosing the real-time diffuser.

The same-order experiment convolves all 4 or 16 ACN channels with a shared short directional FIR starting at 12 ms, plus a separately remapped diffuse response per input in N3D. It preserves W and left test ratios through the directional branch and reaches full measured tail rank. The diffuse branch does not guarantee rotational symmetry. Its 2 s truncated kernel, arbitrary direction remappings and CPU cost need evaluation. It is not available inside the VST3. Compare rotating HOA and W-only inputs through actual decoders next.

## Build record

Windows x64, MSVC 19.51.36260, SDK 10.0.26100.0, CMake 4.3.1, JUCE 8.0.11 commit c352e2489000ffeb9e397051377d75eef2efe641 with embedded VST SDK 3.8.0. Archive SHA-256 521443919F13381581DEF415E03FAC1AA67C9FF04F259D36ACAA5690AB8B4625. Python 3.14, NumPy 2.5.2, SciPy 1.18.1. EAR HOA binary SHA-256 F0E0F9EBB99141F40C54FD670A5F0299156DB81499D127F59F9697E8A015EBB5. Plugin module SHA-256 59481929925BD5AF93DBA65F40624741612132199451F4DE709D7396C813CB22. Release builds are unsigned and local. Review [JUCE licence](https://github.com/juce-framework/JUCE/blob/c352e2489000ffeb9e397051377d75eef2efe641/LICENSE.md) and bundled dependencies before distribution.
