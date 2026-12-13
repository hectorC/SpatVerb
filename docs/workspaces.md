# SpatVerb user guide

[Build and install](build.md) · [Acoustic workspace](images/position.png) · [Creative workspace](images/space.png)

## First listen

In REAPER, put SpatVerb on a multichannel track followed by a matching Ambisonic decoder. For headphones, use third-order ACN/SN3D with IEM BinauralDecoder and monitor its stereo output. Keep raw Ambisonic channels away from hardware outputs. Check the input and output pins. A 36-channel track lets you audition all five orders.

1. Start with mono dialogue or percussion on Channel 1. **Diffuse Field** starts with the reverb tail alone. Raise **Direct sound** from −∞ dB to blend in the original signal. Mono is centred in front, stereo uses ±30° and Ambisonic input retains its directions. Adjust Pre-delay to hear the separation from the source. Click an underlined name to see help in the footer.
2. Select **Room Simulation** and open **Position**. Drag S or L in the plan. Choose **Show height** for elevation. Shift-drag selects the other marker if they overlap. Position changes reflection timing and direction. Move the source in a fixed room and listen to Early reflections in solo.
3. The **Direct sound** level and mute are shared between both models. In Room Simulation, the direct sound follows the source position and distance. Leave the fader at −∞ dB if you have a separate dry track. Direct gain is independent of Reverb gain. Solo more than one component to hear the combination. Muting a component clears its solo.
4. On **Decay**, select **Physical**. The preview shows the calculated targets. The gray timing controls retain your manual values. Change wall materials or dimensions, then select **Manual** to recover your settings.
5. Click **A → B** to copy your current sound, select **B**, then try **Creative → Evolution**. Increase Decay above and add Sway. Switch between A and B during a sustained sound. The mix and routing stay fixed. **Creative changes** lists settings you can reset independently of the shared Decay controls.
6. Select **Stereo pair** or **Ambisonic**. SpatVerb switches to Diffuse Field and preserves your mono room. Click the output format for **Input and output**. Match Ambisonic order and normalization to the input and decoder. Keep monitor levels low for the ACN test, which clears the tail and temporarily replaces the output.

## Reading the displays

The displays follow your current settings. Click an underlined control name to read its description at the bottom of the window.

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
- **Click a dial or slider to focus it**, then use the wheel or arrow keys. Gain steps are 0.5 dB, or 0.1 dB with Shift. The wheel scrolls past unfocused sliders without editing them. Menus ignore wheel changes.
- **Gain faders** have a tick at 0 dB. All five give more travel between −24 and 0 dB. The VST3 automation mapping is unchanged.
- **Resize the window** to suit the track. Each instance remembers its dimensions, including across a project save. The editor fits the available display within its 800 × 650 to 1440 × 1100 limits.

## Reading the meters

**IN and OUT** show the highest sample peak across active channels in dBFS, before input gain and after the final mix. The bars fall at 30 dB per second. The markers and numbers hold the peak for one second before falling. A **red indicator** stays lit after a peak reaches 0 dBFS. Click the meters to clear both indicators and reset peak holds. Check the output of your binaural or speaker decoder separately.

## Floating panels

Click **Mix** to adjust input and reverb levels. Click the output format to open **Input and output**. The sound components summary also opens **Mix** when no component is soloed. Both panels show help at the bottom when you click an underlined name. The **Input and output** panel also lets you change the input signal and stop the ACN test.

**Find a control**, **Presets** and **Creative changes** open over the same workspace. Choose **Close**, press **Escape** or click the dimmed background to return to your place. Edits take effect immediately. Selecting a search result takes you to its control.

## Saving and comparing

The host stores the current sound and routing. The editor keeps its last tabs, comparison slots and up to 100 undoable edits in the plugin instance. Recalling a project resets the comparison slots, editor undo history and temporary solos. The host has its own automation and undo history. Freeze holds live audio only during playback. It cannot restore a previously playing tail from disk.

A/B compares room settings, decay, texture, motion and spatial shaping. Both slots share the input format, output configuration, model, input direction in onset, network preference, levels, mutes, solos and Freeze. Comparison applies parameter changes without loading processor state. Switching tabs or workspaces alone sends no parameter changes.
