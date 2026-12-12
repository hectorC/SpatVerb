# SpatVerb 0.4.0 · Early reflections

[Room studies for headphones](../results/v4/listen.html) · [Editor preview](../results/v4/room.png) · [Shared return routing](routing.md)

## Choose the signal path

| Room mode | Direct sound | Intended use |
|---|---|---|
| Shared return | Excluded | Existing mono or HOA workflow. Room controls have no effect. |
| Room Send | Excluded | A mono source with its dry path already routed, for example an EAR Object. |
| Room Insert | Enabled below 100% Insert wet | A mono track where SpatVerb positions the direct signal and generates the room. |

Room modes use channel 1 or the selected stereo average. Ambisonic input always takes priority and restores the shared wet-only path. Switching modes changes routing. Set the mode before playing. Do not feed an additional dry object when using the direct branch of Room Insert. The host mix should remain at 100%. Host bypass can pass unencoded audio.

## First audition

1. In a new 16-channel REAPER track place a dry mono recording before SpatVerb and one ACN/SN3D binaural decoder after it. Monitor only decoded outputs 1–2 at low level. Start with **Room Send**.
2. In **Room** enable Mute late. Compare 6, 24 and 62 paths on footsteps or claps. Enable Directional memory to add a short source-oriented response. Mute early silences this response and the reflections.
3. Open **Positions**. The room dimensions are in metres. Source and listener coordinates are percentages of the respective dimensions, measured from the rear, right and floor. Increasing X moves forward, Y left and Z upward. Positions stop 5 cm inside the walls. The readout shows separation, active path count and first relative arrival.
4. Open **Surfaces**. Adjust each absorption percentage. At 100% every path touching that surface disappears. High loss adds high-frequency attenuation per hit. Reflective sets all seven percentages to 8, Absorbent sets them to 80, and Mixed restores the defaults. These values are creative starting points.
5. Unmute late to combine the two branches. Pre-delay and Decay affect the late network. Geometry and absorption affect early reflections. Large spaces can put the first image after the late onset. Add late pre-delay if desired.
6. For direct sound from SpatVerb alone, select **Room Insert** and gradually lower Insert wet from 100%. At 0% only the positioned direct signal remains. Direct sound arrives immediately and follows source distance and bearing. The Return wet gain and mute affect the wet field only. The input trim and mute affect both paths. Space shapes and rotates the wet field, leaving direct positioning intact.
7. Freeze sustains the late network. Early arrivals already in flight finish naturally. A direct insert source remains audible. Clear tail empties the delay history.

For a session with many EAR Objects, keep one shared late return. If selected sources need early reflections, add individual Room Send instances with Mute late enabled. A summed mono send cannot retain the original source locations. This build has no link to EAR metadata. Automate the internal position when needed.

## Model and limits

The rectangular image-source model enumerates nonzero reflection tiles with one, two or three surface hits. It uses 343 m/s and the difference between reflected and direct distance for delay. The minimum wet delay is one sample. Pressure falls as inverse distance beyond 1 m and is bounded closer in. A reflection multiplies pressure by the square root of the remaining energy fraction. Extra high loss uses a first-order split near 3.5 kHz with an approximate distance term. These are simplified frequency and material models.

A shared preallocated mono history supports fractional reads. A 30 ms crossfade between complete path sets handles automation without sliding read taps. Rapid updates are coalesced during the fade. The model omits Doppler, occlusion, scattering and imported geometry. The optional directional memory is a separate 128-tap decaying response from 12 to 140 ms. It can remain audible with fully absorbing walls. The room does not change the existing feedback network or its diffusion tuning.

The offline probe accepts the following additional values after the existing DSP and Space parameters, in sequence. Use mode 0, 1 or 2, wet percent, early dB, early mute, late dB, late mute, memory percent, reflection order 1–3, high loss percent, dimensions XYZ, source percentages XYZ, listener percentages XYZ, and six absorption percentages in rear, front, right, left, floor, ceiling order. See tools/compare.py for examples.

## Validation record

Windows x64, Release, JUCE 8.0.11, VST3. The module SHA-256 is A28F4736DBA4A1F12BFA6CA29184AFCF730E6CBCD8D84153C7A459CF3F10BE24. [Pluginval strictness 10](../results/v4/pluginval.txt) passed. Schema 4 accepts 0.1, 0.2 and 0.3 state and restores Shared return for those sessions.

- Release CTest passed in both builds. tests/room.h checks the six isolated walls, all three path counts, gain and direction, fractional arrival at 44.1, 48 and 96 kHz, wet-only rejection, insert endpoints, reset, memory, coincidence and automation. Editor tests exercise mode selection, material preset and state recall.
- The 0.3 probe and new neutral engine matched sample for sample on impulse and rotating HOA inputs at both orders. The REAPER 7.86 renders of the prior 0.2 and 0.3 fixtures matched their new counterparts exactly. [Host comparisons](../results/v4/host.json) had less than 7.3e−8 peak error versus the headless engine. The default room first produced output at sample 245 at 48 kHz. The geometric arrival is 5.12 ms. Room Send and fully wet Insert matched exactly.
- [Binaural studies](../results/v4/listen.html) use IEM, the project's synthetic phrase and matched stereo RMS. [Plotted paths](../results/v4/paths.json) are calculated separately from the plugin. SPARTA and EAR HOA checks cover the existing shared workflow. No full EAR Scene, physical rig or subjective listening approval is claimed.
- [Core benchmark](../results/v4/profile.csv) on an i9-14900HX, 48 kHz, 128 frames, 32 lines, third-order reflections, directional memory and spatial processing enabled measured 0.2244 ms p99 for one instance. Eight serial 64-line instances occasionally exceeded the 2.67 ms deadline. These timings exclude host and decoding cost, moving geometry and long-session dropout tests.

Next listening checks include moving-source transitions, close walls and early-to-late balance with speech. The earlier report of brittle timbre remains open.
