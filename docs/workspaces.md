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

## Room Simulation in v0.13

Select a mono input, choose **Room Simulation**, then open **Acoustic → Room**.

- **Reference distance** defaults to 1 m and ranges from 0.1 to 10 m. A source inside this distance plays at the direct fader level. Beyond it, every doubling of distance lowers the level by about 6 dB. Each early reflection uses its full travel distance and the same reference. The diffuse tail has its own level.
- **Sound travel time** is off by default. Turn it on to delay all three components together by about 2.9 ms per metre between source and listener. The Room display shows the added delay. The first echo is still measured from the direct arrival. An external dry track stays at its original timing.
- **Bass resonances** is active in Physical mode. It emphasizes low notes in the tail according to the room dimensions, surface absorption and the positions of the source and listener. Start at 50%. Try 0% to hear the same tail without the added resonances.

**Physical** adapts the timing and density of the tail to the room. Small rooms develop a diffuse sound sooner. **Manual** preserves your own decay and timing settings. Both settings use the materials for early reflections, and both support the distance controls.

Try a 2 × 2 × 2 m room with Concrete on all six surfaces, including the floor and ceiling. Play a short hit, then a low sustained note. Switch between Early reflections and Late reverb in solo, then listen to both together. Move the listener away from the centre and adjust Bass resonances. To compare room sizes, copy the settings to B and enlarge the room there.

## Reading the displays

The displays follow your current settings. Click an underlined control name to read its description at the bottom of the window.

- **Decay** shows the bass, midrange and treble RT60 targets. The curves illustrate relative timing and use a compressed vertical scale. The texture inside the curves is illustrative.
- **Room and Position** show a floor plan or elevation. The distance is the separation between source and listener. The first echo is timed from the direct arrival. Room also shows the midrange time the surfaces would produce with Physical decay selected.
- **Materials** compares the absorption of six surfaces across three bands. Choose Custom to use a single absorption value across the bands. A dimmed slider retains the saved custom setting. The **All surfaces** menu switches all six faces to Custom and sets absorption and treble loss together. Choose **Reflective** for 8%, **Absorbent** for 80% or **Mixed** for different values by surface. Undo restores the previous materials and values. The three times at the bottom follow your selected decay source.
- **Reflections** plots the calculated paths by arrival time in milliseconds. The three bands share a relative level scale. Coincident arrivals can overlap. The separate directional cue is shown as a percentage.
- **Texture** illustrates echo density and five seconds of diffusion motion. The cycle length follows the motion rate. **Tone** shows treble gain above and below ear level and the three decay targets.
- **Evolution** and **Space** share the **Spatial Image** illustration. It follows one repeating example of a late reverb tail, independent of playback. The globe keeps moving as you switch tabs. It excludes the direct sound and early reflections.
- On **Evolution**, the amber dot marks the starting direction. It moves with Sway and fades as the tail spreads. The image shows the relative decay above and below the listener. Choose **Show decay** to compare those times and see the expansion interval shaded on the graph. Choose **Show image** to return to the globe.
- On **Space**, the ring marks Spatial Focus. It can point in a different direction from the moving dot. Raising Spatial Focus makes that direction more prominent throughout the decay. Roll, Tilt and Rotation turn the entire image, including both markers. The bright line shows the rotated horizon.

## Expansion

**Expansion** sets how gradually each new sound spreads away from its starting direction. At 0% there is no added initial focus. At 25% the spread is quick. At 100% the directional emphasis fades over the full decay. Ongoing sound can keep the start direction audible because new arrivals overlap older tails.

The **Expansion** readout shows the calculated interval in seconds. It follows the longer of the two midrange decay times shown under **Above** and **Below**, including Extended decay or the current Physical room estimate. For example, with 1.36 s above and 0.74 s below, 50% gives 0.68 s. Switching between **Show decay** and **Show image** keeps the same interval. The animation is an example for a single sound, independent of playback.

To hear the spread, set Start azimuth to +90°, turn Sway and Spatial Focus off, and play a short hit followed by silence. Compare 25% and 100%. The tail should stay on the left longer at 100%.

Earlier builds saved Expansion in seconds. Recall preserves the old knob position, so check the new percentage when reopening an older session.

## Hearing Sway

1. In **Creative → Space**, set Spatial Focus to 0%. Release Freeze and solo Late reverb.
2. Open **Evolution**. Set **Expansion** to 75% and both start angles to 0°. Each new sound starts in front and gradually spreads around you.
3. Under **Movement**, try Sway angle at 90° and Sway rate at 0.25 Hz. Listen to sustained audio for several seconds. The tail swings left and right once every four seconds.
4. Reduce Expansion to 0%. Sway still rotates the tail, but the movement can be subtle when sound already surrounds you evenly. The moving dot below the sphere shows the swing independently of the tail's shape. Freeze pauses the swing.

**Vertical decay** changes how long the tail lasts above and below you. The preview illustrates the settings on its own clock. It does not track audio playback or measure the output.

## Spatial Focus

In **Creative → Space**, set **Azimuth** and **Elevation** to aim the reverb. Try +90° azimuth for left, −90° for right or +90° elevation for overhead. At either vertical extreme, Azimuth has no effect.

Raise **Spatial Focus** from 0% to 100% to concentrate the reflections and tail in that direction. At 0% you can set a direction silently. Near 100% a small amount of surrounding reverb remains. For a moving effect, freeze a tail, set focus to 80% and sweep Azimuth.

**Below ↔ above** favours one hemisphere of the surrounding reverb. **Horizon ↔ poles** favours ear level or both vertical extremes. These controls have the most audible effect at low focus. **Roll**, **Tilt** and **Rotation** turn the entire wet field, in that order. Direct sound stays fixed.

**Reset Space** returns these eight controls to their defaults and preserves the settings on the Tone tab. Older sessions keep their Focus amount and direction. The previous Envelopment setting is retired.

## Levels and monitoring

The three top faders balance **Direct sound**, **Early reflections** and **Late reverb**. **Sound components** summarizes the active paths. When you solo one or more components, **Solo active** appears above the summary. Choose **Clear solos** to hear the full mix again without changing any levels or mutes.

The bottom toolbar has two gain faders with separate **Mute** buttons. **Input** adjusts the signal feeding all three components. **Reverb** adjusts early reflections and the late tail together, keeping their balance and leaving direct sound unchanged. Both faders go up to +24 dB. Click either label for help.

All five gain faders show **−∞ dB** at the bottom. Input gain at −∞ stops new sound entering the plugin and lets the existing tail decay. Reverb gain at −∞ silences the reflections and tail while leaving direct sound unchanged.

## Editing controls

- **Drag** a dial vertically or horizontally, or drag a slider horizontally. The value follows the distance you move. Hold **Shift** for one tenth of the usual movement. You can press or release Shift during the drag.
- **Double-click** a dial or slider track to restore its factory value. A dot beside an underlined label marks a changed setting. Unavailable controls are dimmed. Muted faders stay editable.
- **Click the number** or press **Enter** on a focused control to type a value. You can include the displayed unit and use a decimal point or comma. Type `-inf` for silence on any gain fader. Invalid entries leave the previous value in place.
- **Click a dial or slider to focus it**, then use the wheel or arrow keys. Gain steps are 0.5 dB, or 0.1 dB with Shift. The wheel scrolls past unfocused sliders without editing them. Menus ignore wheel changes.
- **Gain faders** have a tick at 0 dB. All five give more travel between −24 and 0 dB.
- **Resize the window** to suit the track. Each instance remembers its dimensions, including across a project save. The editor fits the available display within its 800 × 650 to 1440 × 1100 limits.

## Reading the meters

**IN and OUT** show the highest sample peak across active channels in dBFS, before input gain and after the final mix. The bars fall at 30 dB per second. The markers and numbers hold the peak for one second before falling. A **red indicator** stays lit after a peak reaches 0 dBFS. Click the meters to clear both indicators and reset peak holds. Check the output of your binaural or speaker decoder separately.

## Floating panels

Click the output format to open **Input and output**. This panel lets you change the input signal, set the Ambisonic format and run or stop the ACN test. Click an underlined name for help at the bottom of the panel.

**Find a control**, **Presets** and **Creative changes** open over the same workspace. Choose **Close**, press **Escape** or click the dimmed background to return to your place. Edits take effect immediately. Selecting a search result takes you to its control.

## Factory presets

Open **Presets** and choose a category. Click a row to hear the sound, or step through the list with the up and down arrows. The browser stays open as you play. **Close** keeps the current sound. **Undo** steps back one edit at a time.

| Category | Room Simulation | Diffuse Field |
| --- | --- | --- |
| Physical · 24 sounds for film and music | Try **Narrow Corridor** on footsteps, **Living Room** on dialogue or **Scoring Stage** on an ensemble. | Try **Studio Dialogue** for close speech, **Vocal Plate** for singing or **String Hall** for longer phrases. |
| Experimental · 12 sounds for sound art | **Impossible Room** combines a small space with an 18-second tail. **Moving Corridor** swings the low end from side to side. | **Rising Field** starts below and lasts longer overhead. **Split Spectrum** focuses the treble to the left. |

The **All models** menu filters each category. **Physical** groups sounds by their intended use. It includes both reverb models and both Manual and Physical decay settings. The toolbar shows the preset name while your sound matches it. Room Simulation requires a mono source. Choose **Channel 1** or the mono sum under **Input** to enable those rows. The decay column shows the midrange time, calculated from the room for Physical decay. Bass, treble and vertical decay settings can make parts of the tail last longer or shorter.

Each preset sets the model, room dimensions, surfaces, source and listener positions, decay, spatial input onset, network, Creative controls and component mix. All start with Direct sound at silence. Loading clears solos and releases Freeze. **Keep routing and trims** preserves your input format, output order, normalisation, Input and Reverb levels and their mutes.

Choose **All settings** before loading a preset to recall every plugin parameter. This switches to Channel 1 and third-order ACN/SN3D, sets Input to 0 dB and Reverb to −12 dB, and unmutes both. Room presets become available even if you started with stereo or Ambisonic input. Check your decoder before auditioning. The browser returns to **Keep routing and trims** each time you open it.

## Saving and comparing

The host stores the current sound and routing. The editor keeps its last tabs, comparison slots and up to 100 undoable edits in the plugin instance. Recalling a project resets the comparison slots, editor undo history and temporary solos. The host has its own automation and undo history. Freeze holds live audio only during playback. It cannot restore a previously playing tail from disk.

A/B compares the complete reverb sound, including the model and component mix. Both slots share the input and output formats, Input and Reverb levels and mutes, and Freeze. Solos remain active only for available components. Comparison applies parameter changes without loading processor state. Switching tabs or workspaces alone sends no parameter changes.
