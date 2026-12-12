# First audition and routing

This walkthrough uses Shared return. See the [v0.9 format guide](formats.md) for five orders, stereo pairs and Ambisonic input. For a mono source with its own position, see the [room model guide](room.md). Use Room Send if EAR Object already carries the direct signal.

Start with monitoring low. The raw multichannel WAVs in results are ACN/SN3D. Never audition them directly on speakers or headphones. Use the decoded binaural files in [the listening page](../results/v3/listen.html). For field shaping see the [Space guide](space.md).

## Blank REAPER project

1. Keep the voice and its EAR Object on the dry track. Send its unrendered mono audio to a new 16-channel SpatVerb return. Use a post-fader send at a low level, or pre-fader for independent distance automation. Keep the original object's Scene route.
2. Turn **master/parent send off** on the return before inserting effects. Insert SpatVerb with host mix at 100%, then EAR HOA. Set the output order to 3 and ACN to SN3D in SpatVerb. Pick matching third-order SN3D in EAR HOA. The sound field is already encoded. No panner or decoder belongs between these plugins.
3. For dual mono, leave Input on Channel 1. For stereo check pins 1 and 2 are connected. Choose **Stereo pair** for independent channels. Choose **(L + R) / 2** only if you want a mono sum. Opposite-polarity signals cancel in the sum. REAPER may connect only pin 1 on a mono track. Check that outputs 1–16 go to track channels 1–16 in sequence. For FOA select order 1, match EAR HOA and route only 1–4. The tested configuration keeps a 16-channel track even for FOA.
4. Use an unused contiguous range on the Scene track. Match the audio send range in EAR HOA and include the HOA item in the active programme. Verify the Scene-to-Monitoring channel count. Select **one** of EAR Binaural Monitoring or Monitoring 4+7+0. Apply listener rotation once at playback.
5. With transport running and other sends muted, run ACN test. It clears the tail, replaces input with a −40 dBFS 440 Hz burst on each coefficient at 250 ms intervals and resumes processing automatically. Wet mute silences this generator. Test level is independent of wet gain. Check raw channel meters, since a coefficient does not equal one loudspeaker. Clear tail stops the test. For direction checks route the supplied Directions test file directly into EAR HOA without SpatVerb. Expect front, left, above and rear one second apart.
6. Start at a low send level with the return wet gain at −12 dB. Keep the voice moving with only EAR Object. The common late field stays fixed. Mute input to let the existing tail ring out. Mute wet silences the return while processing continues. Host bypass can send dry sound into the HOA bus. Avoid bypass when testing leakage.

| Order | Source channels | Example Scene channels | Status |
|---|---|---|---|
| 1 | 1–4 | 97–100 | Tested through EAR HOA |
| 2 | 1–9 | 97–105 | Tested through EAR HOA |
| 3 | 1–16 | 97–112 | Tested through EAR HOA |
| 4 | 1–25 | 65–89 | Tested through EAR HOA |
| 5 | 1–36 | 65–100 | Tested through EAR HOA |

The v0.9 EAR HOA checks used a 36-channel track, with contiguous pins and routing set to the first slot. The Scene ranges above are examples. These examples are alternatives. Confirm assignments in each session. The plugin cannot see or reserve EAR channels.

## Imported Atmos session

Save a separate REAPER project copy. Inventory the existing Scene channel assignments, object sends, beds, programmes and monitoring widths. Never replace an existing assignment. With 100 occupied channels in a 128-channel session, 101–116 could work if contiguous and unused. If only four channels are free, use FOA. Keep the ADM master separate from any delivery render. Verify delivery requirements before exporting.

Add a dedicated return as above and test one isolated object first. Mute the original object's route while retaining a pre-fader test send. An immediate copy indicates a parallel dry path, wrong pin, bypass or parent send. If EAR HOA meters move but Scene is silent, check programme membership, Scene range, actual audio send, channel widths and mute/solo.

## Direct binaural audition without EAR

Use a fresh 16-channel track with SpatVerb followed by IEM BinauralDecoder or SPARTA ambiBIN. Select third order, ACN/SN3D explicitly. Send only the decoder's stereo 1–2 output to headphones. Keep all raw HOA pins off the hardware. In the isolated test, SPARTA needed a slower render with two seconds of silence before the first event. Check the first attack and the end of every bounce. IEM decoded successfully at full speed.

## Listening exercise

At fixed azimuth, automate a pre-fader narration send independently from the dry fader. Lower the direct voice while retaining the return, then restore it. Repeat with a moving object. Check that the dry image stays focused. Listen for isolated taps on consonants and percussion. No source-specific room geometry is simulated.

## Ambisonic field input

Start with a 16-channel return. Send the original pre-decoder ACN field to pins 1–4 or 1–16 in sequence. In the FX pin window check every input. A track that previously carried mono may still have only pin 1 connected. Set Output order and ACN normalization to match the source and enable **Ambisonic input**. The same convention applies at both ends. This overrides the mono selector. No order conversion is provided. A true mono-only host bus cannot supply this mode.

HOA directional onset adds a common delayed copy of the diffused field to the feedback network. At 0% only the network remains. This does not guarantee instantaneous isotropy. At high values and zero diffusion a distinct delayed echo can be audible. Compare the two IEM orbit clips in the [0.2 listening room](../results/v2/listen.html).

## Controls and presets

- The main decay control sets the mid band. Low and high ratios shape the loop near 250 Hz and 4 kHz. Extended decay multiplies the mid value by four. Band times are limited to 0.15–80 seconds. The header shows the effective mid value.
- Diffusion spreads excitation over 25 ms. The first arrival is still about 19 ms plus pre-delay. Movement varies the feedback mixing angles. Adjust rate and depth independently.
- **Network** is directly below the three preset buttons. Choose 16, 32 or 64 lines. This setting is saved with the session and cannot be automated. Network changes crossfade for 250 ms into an empty room. Set this before playback if the existing tail must be preserved. A pending selection takes effect on release of Freeze.
- Freeze captures the circulating sound. Play something before enabling it. Release to restore decay. Clear tail empties the room immediately. Live audio is never serialized. If a saved project opens frozen, turn Freeze off to admit new audio.
- Neutral Test selects the legacy 16-line flat 2 s network. Surround Hall uses 32 lines, 1.9 s and 18 ms pre-delay. Suspended Field uses 64 lines, 30 s and 45 ms. All three release freeze and leave trims, mutes, input selection, HOA directional onset, order and normalization untouched.

