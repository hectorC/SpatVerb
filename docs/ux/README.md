# SpatVerb 0.10 · Workspace architecture

[Try the interactive wireframe](index.html) · [Compare the current and proposed controls](inventory.md) · [Check the v0.9 signal paths](../formats.md)

**Acoustic and Creative are two views of the same sound.** Switching views changes the questions the editor puts first. It never selects a preset, changes routing, resets a value, releases Freeze or touches the tail.

This is a design proposal for review. The browser simulates control relationships and calculates room targets locally. It has no audio connection, host automation, live meters or persistent project state. SpatVerb itself remains at v0.9.

## A five-minute review

| Start | Try | What to check |
|---|---|---|
| Startup | Choose **Room Simulation**, open **Position**, move the source and switch back to **Diffuse Field**. | Decay is selected automatically. The four room tabs turn gray. Switch back to Room Simulation and check that Position kept the edit. |
| Dialogue room | Under **Materials**, change the two side curtains to plaster. | Mid decay rises from about 0.88 s to 2.70 s. The source stays put. |
| Same room | Drag S or L on the plan. Choose **Show height**. | Distance and reflection timing change. The decay target stays fixed. The six coordinates remain editable in Position. |
| Same room | Switch to **Creative → Evolution**. Set Decay above to 1.5× and Sway angle to 40°. Switch back. | The previous Acoustic section returns. **Creative changes** lists the edits. Reset them and use Undo to recover them. |
| Same room | Under **Creative → Decay**, select Manual, enter 10 s and enable **Multiply time ×4**. Switch to **Acoustic → Decay**. | Both views show the same 40 s mid target. Physical recovers the estimate. Returning to Manual recalls 40 s. |
| Ambisonic field | Open Acoustic, then Creative. | The input fixes the model to Diffuse Field. Only Decay is available in Acoustic. All Creative tabs remain available. |
| Dialogue room | Unmute Direct sound and set it to −9 dB. Solo Early reflections, then also solo Late reverb. | The two solos combine. Neither operation moves the faders. Clear solos to hear all three. |
| Same room | Choose Diffuse Field, then Room Simulation. Try the same transition by selecting Stereo pair and then Channel 1. | Only the late component remains in Diffuse Field. The room recovers its settings, including the direct level and mute. Temporary solos clear on a model change. |

**SpatVerb opens on Acoustic → Decay** using the **v0.9 defaults** of Diffuse Field, Manual, channel 1, third order, SN3D and 32 lines. **Load example** replaces both comparison slots in the prototype. **Dialogue room** opens a room with physical decay and a pair of side curtains. **Rising room** illustrates a hybrid with seven creative edits. Examples are review aids and do not add factory presets.

## Separate the creative view from the sound

| Decision | Control | What happens |
|---|---|---|
| What am I trying to do? | Acoustic / Creative | Change navigation only. Both workspaces open on Decay the first time you visit them. Each remembers its last available tab until you load another example. |
| What arrives on this track? | Input signal | Channel 1, Mono sum, Stereo pair or Ambisonic. Check the two pins before summing. Match ACN order and normalization for Ambisonic input. |
| What generates the sound? | Reverb model | Diffuse Field generates a tail without geometry. Room Simulation adds positioned reflections and an optional direct path. Spatial inputs use Diffuse Field and retain the last mono choice. |
| What sets the tail length? | Decay source | Physical derives decay and timing from the room. Manual is available in both models and keeps its own stored values. |
| Which parts reach the output? | Sound components | Direct sound, Early reflections and Late reverb have independent gains and mutes. Solo isolates one or more parts temporarily. |

A mixer working on a film can use Acoustic to set a short, natural decay on an existing Ambisonic field. An electroacoustic composer can work with the same positioned reflections and slowly extend the upper tail. Neither task requires changing input format to access the other workspace.

### Shared frame

- **Top** holds tail and surface presets, scoped resets, Undo and A/B. Input and output format open Routing. The reverb model selector is separate. Sound components summarizes the active paths and opens the master Mix controls.
- **Sound components** stays visible in both workspaces. Direct sound starts muted at 0 dB. Early reflections start at −12 dB and Late reverb at 0 dB. All three faders span −60 to +6 dB. Reverb gain trims the early and late paths together. It leaves direct sound alone.
- **Mute and Solo** leave gains intact. Muting a part clears its own solo. Unmute a part before soloing it. Multiple solos combine. **Clear solos** appears above the component summary while any solo is active. Changing the effective model clears solos to avoid hidden selections. Available gains and mutes persist across changes. In Diffuse Field, only Late reverb is available and a solo would be redundant.
- **Acoustic tabs** start with Decay. In Diffuse Field, Room, Materials, Position and Reflections stay visible in gray and cannot be selected. Switching to Diffuse Field from any of them selects Decay, including when stereo or Ambisonic input forces the switch. Restoring Room Simulation enables those tabs and keeps the current selection. Creative navigation stays independent.
- **Centre** holds the current workspace. The right pane explains the result with a plan or decay targets. Narrow windows stack the preview below the controls. Keep the signal path and monitoring controls reachable when the eventual plugin editor scrolls.
- **Bottom** keeps gain values, Mix, Freeze, Clear tail, help and meter positions together. The wireframe deliberately disables audio-only commands. The proposed shipping editor should keep emergency Clear tail and Stop test accessible even in a small window.
- **Find a control** searches old and new labels, host IDs and descriptions. It opens the appropriate section and focuses the control or its help label. Keep this search in the shipping design.

### Feedback and warnings

- **Parameter visibility** stays consistent within each tab. All controls are shown, with unavailable settings grayed out. With Physical decay, the timing controls show saved manual values and the preview shows the room’s active decay targets.
- **Parameter help** appears when you click an underlined name. Hovering over the name shows a question-mark cursor without opening a tooltip. The main window, Mix and Routing reserve space at the bottom for the explanation and a separate **Default · value** label. Describe the audible change in one or two short sentences. Include practical timing, direction or mix guidance where it helps the listener choose a setting. In a short panel, only the controls scroll. Reading help keeps your place.
- **Active controls** show their own state. Freeze tail reads **Tail frozen** until released. The component strips identify muted, soloed and excluded sounds. An active master mute replaces the corresponding footer gain readout with **Muted**. The gain stays editable in Mix.
- **Automatic choices** are explained beside the affected setting. Stereo and Ambisonic inputs mark Diffuse Field as **Fixed by input**. Routing shows the network target and identifies any increase required by the selected order.
- **Warnings** appear above the workspace when a master mute blocks the whole solo selection or fully absorbing surfaces leave no active output. The action focuses the relevant mute or material control. Deliberately muting all components leaves **All silent** in the summary. The prototype cannot detect host routing faults.

## Workspace map

| Acoustic | Task | Main feedback |
|---|---|---|
| Decay | Set decay, pre-delay, buildup, bass and treble decay, and diffusion. | Physical shows the room’s timing and keeps Diffusion editable. Manual restores your timing settings. |
| Room | Set dimensions in metres and choose the decay source. | Room proportions, distance, first reflection, three target times. |
| Materials | Choose a profile for each face or recall that face's Custom absorption. | Low, mid and high absorption, plus the impact on linked decay. |
| Position | Place the source and listener in plan or elevation. | X runs rear to front, Y right to left and Z floor to ceiling. The controls store percentages. |
| Reflections | Set image depth and the source direction cue. Balance levels in Sound components. | Explain the effect of each mute and distinguish the source direction cue from spatial input onset. |

| Creative | Task | Main feedback |
|---|---|---|
| Decay | Set decay, pre-delay, buildup, bass and treble decay, and diffusion. | Physical shows the room’s timing and keeps Diffusion editable. Manual restores your timing settings. |
| Texture | Set diffusion, grain, pitch drift and internal motion. | Distinguish pitch variation from motion inside the feedback network. |
| Tone | Shape bass/treble duration and enable vertical tone. | Decay ratios change time. Treble gains above and below change level. |
| Space | Set envelopment, directional focus, height balance, spread and rotation. | The whole wet signal moves. Direct sound stays fixed. |
| Evolution | Set decay above and below, expansion direction and sway. | Effective upper and lower times, including the base time and multiplier. |

The [inventory](inventory.md) assigns a primary home, label, range, default, dependency and explanation to each host ID. Both workspaces share the same Decay controls, help and preview. Texture also gives access to Diffusion, and Tone repeats Bass decay and Treble decay. Editing any of these controls updates the same setting in both workspaces. The component strip keeps levels in one place. Freeze stays in the shared frame. The view selector has no host parameter.

## Rules that prevent surprises

1. **Keep inactive values.** Room-derived decay replaces the effective RT60, multiplier, ratios, pre-delay and buildup. It also shapes the send into the late network. Show the stored manual time before switching. Never overwrite it with an estimate. Moving S or L affects early timing and can change the linked pre-delay. It does not change the room's RT60 estimate.
2. **Explain inactive controls.** A bypassed room shows the cause and a route to an applicable control. A preset material shows coefficients until Custom is selected. Disable dependent controls with their prerequisite visible. Examples include vertical treble gains, expansion angles and sway rate. A muted branch can still be edited in preparation for unmuting.
3. **Keep edits discoverable.** Creative changes compares the controls whose primary home is Creative against their factory values. Shared Decay controls, including Diffusion, stay outside this count and the Creative reset. Routing and mix edits also stay outside the count. List inactive deviations as stored. The count describes deviations, not audibility or the last workspace visited. A scoped reset affects only listed IDs and is undoable.
4. **Separate targets from sound.** Decay bars are approximate targets. A different upper/lower ratio changes the corresponding mid target. Freeze holds the current feedback state. Full absorption with room-derived decay silences the room. Mute reverb can still leave direct sound. The ACN test bypasses normal gain staging. Never imply that the editor has verified the DAW's pin connections.
5. **Preserve spatial routing.** The proposed Input signal menu reads Ambisonic whenever the existing override is on. Choosing Ambisonic changes only the override. Selecting another input writes the source choice, then clears the override. Returning to mono restores the stored model and component mix. The editor must follow host automation on both IDs. Keep the existing choice ordering and IDs.
6. **Show effective capacity.** Display the requested network and any automatic minimum. Order 4 requires at least 32 lines and order 5 requires 64. During Freeze distinguish a pending change from the running bank. The prototype assumes the full 36-channel bus. In JUCE use the negotiated width, preserve bus-limit warnings and surface inadequate input width as a mute reason.

## Actions and state

| Action | Proposed scope |
|---|---|
| Undo | One complete drag, typed edit, menu choice, preset, reset or A/B operation. The prototype holds the last 100 operations. In the plugin, coordinate with DAW undo and automation. |
| A / B and copy arrow | Compare room, surfaces, time, texture, tone, spatial shaping and evolution. The arrow copies the active side to the other. Both slots start equal. Routing, network preference, spatial input onset, mix, mutes and Freeze remain common. Only parameter values are copied. |
| Neutral Test, Surround Hall, Suspended Field | Keep the v0.9 tail-only preset scope, including network preference and releasing Freeze. These presets can change stored manual values under Physical decay. Warn before applying. They are separate from Load example. |
| Reflective, Mixed, Absorbent | Set all six material menus to Custom and write the six absorption values plus extra treble loss. |
| Reset Space / Reset Evolution | Preserve the current scopes of 12 wet-field controls including vertical tone, and 8 evolution controls respectively. |
| Clear tail / Stop test | Stop test and clear histories. Do not reset parameters. The wireframe reserves the button. |
| Run ACN test | Place in Routing. Explain the −40 dBFS sequential test, wet mute behaviour, replacement of normal output and tail clearing before starting it. Audio is disabled in the study. |
| Input, output, faults | Preserve the existing readouts. The output peak includes direct sound when present. No fabricated activity in the wireframe. |

## Implementation boundary

The source audit covers all 73 current host parameters. The prototype replaces the complementary wet percentage with independent levels, reuses the model selector with two choices, and adds direct gain, direct mute and three solo states. This gives 77 entries in the review index. Solo is temporary monitoring state. The production DSP still needs independent direct gain, component monitoring and late trim in Diffuse Field. No plugin state migration is implemented here.

For the future DSP, map the current Shared Return to Diffuse Field and both Room Send and Room Insert to Room Simulation. To preserve an existing wet fraction w, scale the direct path by 1 − w and the combined reverb by w, handling zero with a mute. Review range limits before migration. These legacy terms belong only in compatibility and DAW routing notes. A Natural–Abstract macro and an integrated speaker decoder remain outside this review. The final artwork, type, colours and window dimensions remain open.

After review, implement a read-only view model first. Subscribe to the existing state and compute eligibility and readouts without writing host values. Replace navigation and bindings next, then add compound gestures, comparison slots and search. A view change must make zero host writes, trigger no automation gestures and leave a running tail sample-identical. Do not implement A/B with processor state recall, which currently clears the engine. Real-time automation, screen reader navigation, focus at minimum editor size, host undo, live audio and DAW recall still need plugin-level validation.

## Maintenance

Run `python tools/check_ux.py` from the repository root for the source audit and headless browser checks. Set the CHROME environment variable if needed. The browser test exercises all 77 proposed controls, independent component gains, feedback and warning actions, layout stability during parameter help, Freeze, Solo and Mute, switching, material estimates, position changes, manual recall, input bypass, reset, undo and A/B. It cannot verify live DSP behaviour.

Edit the proposed names and explanations in [the inventory generator](../../tools/ux_inventory.py). Run `python tools/ux_inventory.py` to refresh the Markdown and JavaScript catalogue from the actual JUCE layout and material table. The illustrative dependencies and time estimates in [model.js](model.js) mirror the current engine. The production editor should use the C++ source of truth.
