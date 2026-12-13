# SpatVerb 0.12.1 · Instrument editor

[Windows VST3 bundle](../results/SpatVerb-0.12.1-win64.zip) · [Single-file build](../results/v12/SpatVerb.vst3) · [Control reference](ux/inventory.md)

## First listen

In REAPER, put SpatVerb on a multichannel track followed by a matching Ambisonic decoder. For headphones, use third-order ACN/SN3D with IEM BinauralDecoder and monitor its stereo output. Keep raw Ambisonic channels away from hardware outputs. Check the input and output pins. A 36-channel track lets you audition all five orders.

1. Start with mono dialogue or percussion on Channel 1. **Diffuse Field** starts with the reverb tail alone. Raise **Direct sound** from −∞ dB to blend in the original signal. Mono is centred in front, stereo uses ±30° and Ambisonic input retains its directions. Adjust Pre-delay to hear the separation from the source. Click an underlined name to see help in the footer.
2. Select **Room Simulation** and open **Position**. Drag S or L in the plan. Choose **Show height** for elevation. Shift-drag selects the other marker if they overlap. Position changes reflection timing and direction. Move the source in a fixed room and listen to Early reflections in solo.
3. The **Direct sound** level and mute are shared between both models. In Room Simulation, the direct sound follows the source position and distance. Leave the fader at −∞ dB if you have a separate dry track. Direct gain is independent of Reverb gain. Solo more than one component to hear the combination. Muting a component clears its solo.
4. On **Decay**, select **Physical**. The preview shows the calculated targets. The gray timing controls retain your manual values. Change wall materials or dimensions, then select **Manual** to recover your settings.
5. Click **A → B** to copy your current sound, select **B**, then try **Creative → Evolution**. Increase Decay above and add Sway. Switch between A and B during a sustained sound. The mix and routing stay fixed. **Creative changes** lists settings you can reset independently of the shared Decay controls.
6. Select **Stereo pair** or **Ambisonic**. SpatVerb switches to Diffuse Field and preserves your mono room. Click the output format for **Input and output**. Match Ambisonic order and normalization to the input and decoder. Keep monitor levels low for the ACN test, which clears the tail and temporarily replaces the output.

## Reading the displays

[Browse the native captures](visual/gallery.html) with the left and right arrow keys. Run the editor check below to regenerate the captures after a clean checkout.

- **Decay** shows the bass, midrange and treble RT60 targets. The curves illustrate relative timing and use a compressed vertical scale. The texture inside the curves is illustrative.
- **Room and Position** show a floor plan or elevation. The distance is the separation between source and listener. The first echo is timed from the direct arrival. Room also shows the midrange time the surfaces would produce with Physical decay selected.
- **Materials** compares the absorption of six surfaces across three bands. Choose Custom to use a single absorption value across the bands. A dimmed slider retains the saved custom setting. The three times at the bottom follow your selected decay source.
- **Reflections** plots the calculated paths by arrival time in milliseconds. The three bands share a relative level scale. Coincident arrivals can overlap. The separate directional cue is shown as a percentage.
- **Texture** illustrates echo density and five seconds of diffusion motion. The cycle length follows the motion rate. **Tone** shows treble gain above and below ear level and the three decay targets.
- **Space** illustrates directional weighting and rotation. The light dot marks the rotated front and the bright ring traces the rotated horizon. The shape represents the control settings. It does not measure a live Ambisonic signal.
- **Evolution** compares the midrange decay targets above and below the listener. The shaded interval shows expansion time. A dashed line indicates matching times.

All five gain faders show **−∞ dB** at the bottom. Input gain at −∞ stops new sound entering the plugin and lets the existing tail decay. Reverb gain at −∞ silences the reflections and tail while leaving direct sound unchanged.

## Editing controls

- **Drag** a dial vertically or horizontally, or drag a slider horizontally. The value follows the distance you move. Hold **Shift** for one tenth of the usual movement. You can press or release Shift during the drag.
- **Double-click** a dial or slider track to restore its factory value. A dot beside an underlined label marks a changed setting. Unavailable controls are dimmed. Muted faders stay editable.
- **Click the number** or press **Enter** on a focused control to type a value. You can include the displayed unit and use a decimal point or comma. Type `-inf` for silence on any gain fader. Invalid entries leave the previous value in place.
- **Click a slider to focus it**, then use the wheel or arrow keys. Gain steps are 0.5 dB, or 0.1 dB with Shift. The wheel scrolls past unfocused sliders without editing them. Menus ignore wheel changes.
- **Gain faders** have a tick at 0 dB. All five give more travel between −24 and 0 dB. The VST3 automation mapping is unchanged.
- **Resize the window** to suit the track. Each instance remembers its dimensions, including across a project save. The editor fits the available display within its 800 × 650 to 1440 × 1100 limits. [Compact view](../results/v12/small.png)

## Reading the meters

[IN and OUT](../results/v12/meters.png) show the highest sample peak across active channels in dBFS, before input gain and after the final mix. The bars fall at 30 dB per second. The markers and numbers hold the peak for one second before falling. A [red indicator](../results/v12/overload.png) stays lit after a peak reaches 0 dBFS. Click the meters to clear both indicators and reset peak holds. Check the output of your binaural or speaker decoder separately.

## Floating panels

Click the Sound Components summary for [Mix](../results/v12/mix.png) or the output format for [Input and output](../results/v12/routing.png). Both panels show help at the bottom when you click an underlined name. Input and output also lets you change the input signal and stop the ACN test.

[Find a control](../results/v12/find.png), [Presets](../results/v12/presets.png) and [Creative changes](../results/v12/changes.png) open over the same workspace. Choose **Close**, press **Escape** or click the dimmed background to return to your place. Edits take effect immediately. Selecting a search result takes you to its control.

## Saving and comparing

The host stores the current sound and routing. The editor keeps its last tabs, comparison slots and up to 100 undoable edits in the plugin instance. Recalling a project resets the comparison slots, editor undo history and temporary solos. The host has its own automation and undo history. Freeze holds live audio only during playback. It cannot restore a previously playing tail from disk.

A/B compares room settings, decay, texture, motion and spatial shaping. Both slots share the input format, output configuration, model, input direction in onset, network preference, levels, mutes, solos and Freeze. Comparison applies parameter changes without loading processor state. Switching tabs or workspaces alone sends no parameter changes.

The earlier Shared return opens in Diffuse Field. Room Send and Room Insert map to Room Simulation. On recall of an old insert, the wet percentage is split between direct gain and reverb gain, with silence represented by a mute. Finite gain ranges and rounding can limit exact agreement. Automation of the retired Insert wet parameter is not converted. Keep a copy of any earlier project before resaving.

## Reproducing the checks

After building the Release targets, run the following from the project root. The workspace host check creates its own test tone. The other host suites require the listening assets and dependencies described in the [build guide](../README.md) and [format guide](formats.md).

~~~powershell
ctest --test-dir build/win -C Release --output-on-failure
python tools/check_ux.py
New-Item -ItemType Directory -Force results/v12 | Out-Null
build/win/Release/editor_check.exe results/v12
pwsh -File tools/host.ps1 -WorkspaceOnly
pwsh -File tools/host.ps1 -FormatsOnly
pwsh -File tools/host.ps1
~~~

The editor test checks fine adjustment, typed values, fader response, peak indicators, window size recall, shared settings, independent tab memory, navigation without host writes, drag gestures, comparison, undo, preset scopes, project recall and component isolation. It compares two running tails sample by sample across navigation and an identical A/B switch. The browser checks cover the offline design study.

- [REAPER automation](../results/v12/automation.json) checks saved gain and mute envelopes on the isolated direct signal in both models.
- [0.10 format results](../results/v10/host.json) cover orders 1–5, stereo and mono sum, EAR HOA pass-through and IEM binaural renders. The five Ambisonic impulse comparisons had peak errors below 0.00000006 against the reference.
- [0.10 room and spatial results](../results/v10/rooms/host.json) include early-only, combined components, materials, motion and legacy projects. The combined direct and reverb test uses unity component levels.

These are Windows render and editor checks. Listening quality, physical loudspeaker playback, full EAR Scene delivery and other hosts still need evaluation.
