# SpatVerb project direction

These notes describe the original design goals for SpatVerb. See the [user guide](workspaces.md) for the current effect.

## Creative and production priorities

- Aim for the quality expected in immersive film mixing. Support convincing rooms and imaginary spaces, including very long, evolving electroacoustic tails. Treat 20 seconds as an initial test range. Establish an extended limit through stability and listening tests.
- Support EAR, IEM and SPARTA workflows. Ambisonic input to Ambisonic output is a core use case alongside the shared mono return.
- Make independent upper and lower field colour and decay optional. With the feature off, preserve the neutral baseline.
- Evaluate primarily through binaural monitoring, with multichannel checks when a room is available. No particular commercial reference or recording has been selected.
- Keep the initial editor simple. Defer custom visualization.

## Proposed first experiments

1. Keep milestones 0 and 1 focused on the Windows VST3, headless tests and a wet-only mono return. Test first- and third-order symmetric buses early. Use a diagnostic pass-through to verify every input and output channel after REAPER project recall. Keep this separate from wet processing.
2. After the baseline, prototype same-order Ambisonic processing alongside sound-quality work. Compare a rotating directional signal with an omnidirectional input. Listen for preserved orientation at onset and increasing diffusion over time. Verify through each suite separately.
3. Compare neutral and extended tails at matched levels before adding independent upper and lower decay. Test sustained input and abrupt stops as well as impulses.

Use JUCE 8 provisionally for the host wrapper and keep DSP independent. Revisit the wrapper if REAPER layout tests reveal a limitation. No host compatibility or listening results are implied by this plan.
