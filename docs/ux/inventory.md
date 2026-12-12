# SpatVerb 0.10 · Parameter inventory

[Open the interactive wireframe](index.html) · [Read the design decisions](README.md)

These are the 73 controls in the v0.9 host layout, in host order. Names in the proposed column are editor labels. The two input rows share one selector. Ranges and defaults in the host table describe v0.9. Reverb model and Preferred network correspond to non-automatable choices. Availability describes the proposed editor. Muting and Freeze can also suspend audible changes.

## Input, output and network

| Host ID | Current label | Proposed label | Location | Range or choices | Default | Available when | Purpose |
|---|---|---|---|---|---|---|---|
| `rt` | Decay RT60 (s) | Decay time | Decay | 0.15 to 20 s | 1.8 s | Manual decay, including when Room is bypassed | Set the time it takes the midrange of the tail to drop by 60 dB. Longer times let sounds overlap more. |
| `pre` | Pre-delay (ms) | Pre-delay | Decay | 0 to 250 ms | 0 ms | Manual decay, including when Room is bypassed | Delay the tail to separate it from the original sound. At 0 ms, the tail typically starts about 19 ms after the input. |
| `trim` | Input (dB) | Input gain | Mix | -60 to 12 dB | 0 dB | Always | Adjust the level going into SpatVerb. This affects the direct sound, early reflections and reverb tail together. |
| `wet` | Wet (dB) | Reverb gain | Mix | -60 to 12 dB | -12 dB | Always | Adjust the early reflections and reverb tail together. The direct sound stays at the same level. |
| `mute` | Mute input / keep tail | Mute input | Mix | Off / On | Off | Always | Mute the incoming sound, including the direct signal. Use this to hear the existing tail decay on its own. |
| `order` | Output order | Ambisonic order | Routing | 1  /  4 ch / 2  /  9 ch / 3  /  16 ch / 4  /  25 ch / 5  /  36 ch | 3  /  16 ch | Always | Higher orders give you finer control over direction and use more channels. Match the order to your decoder. |
| `norm` | ACN | Normalization | Routing | SN3D / N3D | SN3D | Always | Match SN3D or N3D to the Ambisonic input and decoder. A mismatch changes the balance between channels. |
| `source` | Input | Input signal | Routing | Channel 1 / (L + R) / 2 / Stereo pair (+/- 30 deg) | Channel 1 | Always | Choose mono, stereo or Ambisonic audio. Mono sum combines left and right, so sounds with opposite polarity can cancel. |
| `silence` | Mute wet | Mute reverb | Mix | Off / On | Off | Always | Mute the early reflections and tail while the reverb keeps running. You can still hear the direct sound. |
| `hoa` | Ambisonic input override | Input signal · Ambisonic | Routing | Off / On | Off | Always | Use an Ambisonic mix as the input to Diffuse Field. Match the order and normalization to your mix and decoder. |
| `memory` | Spatial input onset (%) | Input direction in onset | Routing | 0 to 100 % | 35 % | Stereo pair or Ambisonic | Raise this to preserve more of the original direction as the reverb begins. High settings can produce a distinct echo. |
| `diffuse` | Diffusion (%) | Diffusion | Decay | 0 to 100 % | 100 % | Always | Control the density at the start of the tail. Increase diffusion for a smoother sound with fewer distinct echoes. |
| `low` | Low decay ratio | Bass decay | Decay | 0.25 to 2 × | 1.1 × | Manual decay, including when Room is bypassed | Set bass decay relative to the midrange. Values below 1× shorten the bass and values above 1× let it last longer. |
| `high` | High decay ratio | Treble decay | Decay | 0.1 to 1.5 × | 0.42 × | Manual decay, including when Room is bypassed | Set how long the treble lasts relative to the midrange. Lower values make the tail darken more quickly. |
| `motion` | Movement (%) | Diffusion motion | Creative / Texture | 0 to 100 % | 15 % | Always | Vary the texture of the tail over time without bending the pitch. Freeze pauses this movement. |
| `speed` | Movement rate (Hz) | Motion rate | Creative / Texture | 0.02 to 1 Hz | 0.15 Hz | Diffusion motion above zero | Set how quickly the texture of the tail changes. At 0.2 Hz each cycle takes five seconds. |
| `size` | Network | Preferred network | Routing | 16 lines / 32 lines / 64 lines | 32 lines | Always | Higher settings can make the tail denser and use more CPU. Changing this setting fades out the current tail. |
| `long` | Extended decay (x4) | Multiply time ×4 | Decay | Off / On | Off | Manual decay, including when Room is bypassed | Make the reverb last four times as long, up to 80 seconds. A 5 s decay becomes 20 s. |
| `freeze` | Freeze | Freeze tail | Decay | Off / On | Off | Always | Sustain the current tail and keep new sounds out of it. Release Freeze to let the tail fade again. |

## Wet field

| Host ID | Current label | Proposed label | Location | Range or choices | Default | Available when | Purpose |
|---|---|---|---|---|---|---|---|
| `envelopment` | Envelopment (%) | Envelopment | Creative / Space | 0 to 100 % | 100 % | Always | Lower this to emphasize reverb in front of the listener. At 100% the reverb can surround the listener evenly. |
| `bias` | Directional bias (%) | Focus amount | Creative / Space | 0 to 100 % | 0 % | Always | Raise this to hear more reverb from one direction. Use azimuth and elevation to aim it. |
| `azimuth` | Azimuth (deg) | Focus azimuth | Creative / Space | -180 to 180 ° | 0 ° | Focus amount above zero | Aim the reverb around the listener. 0° is in front, +90° is left and −90° is right. |
| `elevation` | Elevation (deg) | Focus elevation | Creative / Space | -90 to 90 ° | 0 ° | Focus amount above zero | Aim the reverb above or below the listener. From ear level at 0°, positive angles point up and negative angles point down. |
| `height` | Lower / upper (%) | Below ↔ above | Creative / Space | -100 to 100 % | 0 % | Always | Shift the balance of the reverb vertically. Positive values favour sound from above and negative values favour sound from below. |
| `spread` | Horizon / poles (%) | Horizon ↔ poles | Creative / Space | -100 to 100 % | 0 % | Always | Negative values emphasize reverb at ear level. Positive values emphasize sound from overhead and directly below. |
| `colour` | Vertical colour | Vertical tone | Creative / Tone | Off / On | Off | Always | Adjust the brightness of the reverb above and below the listener separately. The decay times stay the same. |
| `upper` | Upper highs (dB) | Treble above | Creative / Tone | -12 to 6 dB | 0 dB | Vertical tone on | Boost or cut the treble in the reverb above the listener. Reduce it for a darker sound overhead. |
| `lower` | Lower highs (dB) | Treble below | Creative / Tone | -12 to 6 dB | 0 dB | Vertical tone on | Boost or cut the treble in the reverb below the listener. Raise it to make reflections from below sound brighter. |
| `yaw` | Wet yaw (deg) | Rotate left / right | Creative / Space | -180 to 180 ° | 0 ° | Always | Turn the reflections and tail around the listener. Positive angles turn the sound to the left, negative angles to the right. |
| `pitch` | Wet pitch (deg) | Tilt up / down | Creative / Space | -180 to 180 ° | 0 ° | Always | Tilt the reflections and tail up or down. Positive angles raise the sound in front of the listener and lower it behind. |
| `roll` | Wet roll (deg) | Roll | Creative / Space | -180 to 180 ° | 0 ° | Always | Tilt the reflections and tail from side to side. Positive angles raise the left side and lower the right. |

## Room and balance

| Host ID | Current label | Proposed label | Location | Range or choices | Default | Available when | Purpose |
|---|---|---|---|---|---|---|---|
| `roomMode` | Room mode | Reverb model | Routing | Shared return / Room Send / Room Insert | Shared return | Channel 1 or mono sum | Diffuse Field creates a reverb tail. Room Simulation adds early reflections and lets you position the direct sound. |
| `roomWet` | Insert wet (%) | Independent levels | Sound components | 0 to 100 % | 100 % | Replaced in the prototype | Use separate levels for the direct sound, early reflections and reverb tail. |
| `earlyDb` | Early gain (dB) | Early reflection gain | Sound components | -60 to 6 dB | -12 dB | Room Simulation with mono input | Adjust the level of the first reflections and the source direction cue. Raise it to hear more of the room around the source. |
| `earlyMute` | Mute early | Mute early reflections | Sound components | Off / On | Off | Room Simulation with mono input | Mute the early reflections and the source direction cue. The room can still determine how long the tail lasts. |
| `lateDb` | Late gain (dB) | Late reverb gain | Sound components | -60 to 6 dB | 0 dB | Always | Adjust the level of the reverb tail. In Room Simulation, use it to balance the tail against the early reflections. |
| `lateMute` | Mute late | Mute late reverb | Sound components | Off / On | Off | Always | Mute the tail while it continues to decay. Unmute to hear what remains. |
| `roomMemory` | Directional memory (%) | Source direction cue | Acoustic / Reflections | 0 to 100 % | 0 % | Active room with early reflections on | Add short reflections from the direction of the source. Raise this to make the source easier to locate in the reverb. |
| `bounces` | Reflections | Reflection depth | Acoustic / Reflections | First order (6) / Up to second (24) / Up to third (62) | Up to second (24) | Active room with early reflections on | Choose how many times sound can bounce on its way to the listener. More bounces give a denser pattern of reflections. |
| `wallHF` | High loss per hit (%) | Treble loss per hit | Acoustic / Materials | 0 to 100 % | 25 % | Room Simulation with mono input | Reduce the treble each time sound reflects off a surface. Higher settings also shorten treble decay in Physical mode. |

## Geometry and absorption

| Host ID | Current label | Proposed label | Location | Range or choices | Default | Available when | Purpose |
|---|---|---|---|---|---|---|---|
| `length` | Length X (m) | Length | Acoustic / Room | 2 to 100 m | 12 m | Room Simulation with mono input | Set the distance from rear to front. Larger rooms tend to have later reflections and longer tails in Physical mode. |
| `width` | Width Y (m) | Width | Acoustic / Room | 2 to 100 m | 9 m | Room Simulation with mono input | Set the distance from right to left. Larger rooms tend to have later reflections and longer tails in Physical mode. |
| `heightM` | Height Z (m) | Height | Acoustic / Room | 2 to 100 m | 5 m | Room Simulation with mono input | Set the distance from floor to ceiling. Larger rooms tend to have later reflections and longer tails in Physical mode. |
| `sx` | Source X (%) | Source · X | Acoustic / Position | 0 to 100 % | 67 % | Room Simulation with mono input | Move the source from rear to front. This changes when the early reflections arrive and where you hear them. |
| `sy` | Source Y (%) | Source · Y | Acoustic / Position | 0 to 100 % | 50 % | Room Simulation with mono input | Move the source from right to left. This changes when the early reflections arrive and where you hear them. |
| `sz` | Source Z (%) | Source · Z | Acoustic / Position | 0 to 100 % | 32 % | Room Simulation with mono input | Move the source from floor to ceiling. This changes when the early reflections arrive and where you hear them. |
| `lx` | Listener X (%) | Listener · X | Acoustic / Position | 0 to 100 % | 50 % | Room Simulation with mono input | Move the listener from rear to front. This changes when the early reflections arrive and where you hear them. |
| `ly` | Listener Y (%) | Listener · Y | Acoustic / Position | 0 to 100 % | 50 % | Room Simulation with mono input | Move the listener from right to left. This changes when the early reflections arrive and where you hear them. |
| `lz` | Listener Z (%) | Listener · Z | Acoustic / Position | 0 to 100 % | 32 % | Room Simulation with mono input | Move the listener from floor to ceiling. This changes when the early reflections arrive and where you hear them. |
| `rearWall` | Rear absorption (%) | Rear absorption | Acoustic / Materials | 0 to 100 % | 25 % | Active room and Custom on this face | Raise this to reduce reflections from the rear wall equally at all frequencies. At 100% the surface reflects no sound. |
| `frontWall` | Front absorption (%) | Front absorption | Acoustic / Materials | 0 to 100 % | 25 % | Active room and Custom on this face | Raise this to reduce reflections from the front wall equally at all frequencies. At 100% the surface reflects no sound. |
| `rightWall` | Right absorption (%) | Right absorption | Acoustic / Materials | 0 to 100 % | 25 % | Active room and Custom on this face | Raise this to reduce reflections from the right wall equally at all frequencies. At 100% the surface reflects no sound. |
| `leftWall` | Left absorption (%) | Left absorption | Acoustic / Materials | 0 to 100 % | 25 % | Active room and Custom on this face | Raise this to reduce reflections from the left wall equally at all frequencies. At 100% the surface reflects no sound. |
| `floorWall` | Floor absorption (%) | Floor absorption | Acoustic / Materials | 0 to 100 % | 15 % | Active room and Custom on this face | Raise this to reduce reflections from the floor equally at all frequencies. At 100% the surface reflects no sound. |
| `ceilingWall` | Ceiling absorption (%) | Ceiling absorption | Acoustic / Materials | 0 to 100 % | 45 % | Active room and Custom on this face | Raise this to reduce reflections from the ceiling equally at all frequencies. At 100% the surface reflects no sound. |

## Texture and evolution

| Host ID | Current label | Proposed label | Location | Range or choices | Default | Available when | Purpose |
|---|---|---|---|---|---|---|---|
| `buildup` | Buildup (ms) | Buildup | Decay | 0 to 500 ms | 0 ms | Manual decay, including when Room is bypassed | Set how gradually the reverb builds after each sound. Longer times give the tail a softer start. |
| `texture` | Texture / grain (%) | Grain | Creative / Texture | 0 to 100 % | 0 % | Always | Make individual echoes in the tail more distinct. High settings can produce audible repeats on speech and percussion. |
| `modulation` | Delay modulation (%) | Pitch drift | Creative / Texture | 0 to 100 % | 0 % | Always | Add gradual pitch changes to the tail. Higher settings make the pitch bend more obvious on sustained notes. |
| `upperTime` | Upper decay ratio | Decay above | Creative / Evolution | 0.25 to 2 × | 1 × | Always | Adjust how long the tail lasts above the listener. At 2× it lasts twice as long as the main decay setting. |
| `lowerTime` | Lower decay ratio | Decay below | Creative / Evolution | 0.25 to 2 × | 1 × | Always | Adjust how long the tail lasts below the listener. At 0.5× it fades in half the main decay time. |
| `expansion` | Expansion (s) | Expansion time | Creative / Evolution | 0 to 5 s | 0 s | Always | Set how long the tail stays focused in one direction before spreading around the listener. At 0 s the effect is off. |
| `startAz` | Start azimuth (deg) | Start azimuth | Creative / Evolution | -180 to 180 ° | 0 ° | Expansion time above zero | Set the direction of the tail before it spreads or rotates. 0° is in front, +90° is left and −90° is right. |
| `startEl` | Start elevation (deg) | Start elevation | Creative / Evolution | -90 to 90 ° | 0 ° | Expansion time above zero | Aim the start of the tail before it spreads. Positive angles place it above the listener and negative angles below. |
| `focusTone` | Focus lows / highs (%) | Focus bass ↔ treble | Creative / Evolution | -100 to 100 % | 0 % | Expansion time above zero | Choose which frequencies sound most focused as the tail begins. Negative values favour bass and positive values favour treble. |
| `sway` | Sway width (deg) | Sway angle | Creative / Evolution | 0 to 180 ° | 0 ° | Always | Set how far the tail swings left and right. At 0° the movement stops. |
| `swayRate` | Sway rate (Hz) | Sway rate | Creative / Evolution | 0.01 to 0.5 Hz | 0.08 Hz | Sway angle above zero | Set the speed of the side-to-side movement. At 0.1 Hz a full cycle takes 10 seconds. |

## Decay source

| Host ID | Current label | Proposed label | Location | Range or choices | Default | Available when | Purpose |
|---|---|---|---|---|---|---|---|
| `tailModel` | Late decay | Decay source | Decay | Manual / From room | Manual | Room Simulation with mono input | Physical uses room size and materials to set decay, pre-delay and buildup. Manual restores your own settings. |

## Materials

| Host ID | Current label | Proposed label | Location | Range or choices | Default | Available when | Purpose |
|---|---|---|---|---|---|---|---|
| `rearMat` | Rear material | Rear material | Acoustic / Materials | Custom / Concrete / Glass / Wood / Plaster / Carpet / Curtain / Acoustic panel | Custom | Room Simulation with mono input | Choose a material for the rear wall. Softer finishes usually reflect less treble and can shorten the tail in Physical mode. |
| `frontMat` | Front material | Front material | Acoustic / Materials | Custom / Concrete / Glass / Wood / Plaster / Carpet / Curtain / Acoustic panel | Custom | Room Simulation with mono input | Choose a material for the front wall. Softer finishes usually reflect less treble and can shorten the tail in Physical mode. |
| `rightMat` | Right material | Right material | Acoustic / Materials | Custom / Concrete / Glass / Wood / Plaster / Carpet / Curtain / Acoustic panel | Custom | Room Simulation with mono input | Choose a material for the right wall. Softer finishes usually reflect less treble and can shorten the tail in Physical mode. |
| `leftMat` | Left material | Left material | Acoustic / Materials | Custom / Concrete / Glass / Wood / Plaster / Carpet / Curtain / Acoustic panel | Custom | Room Simulation with mono input | Choose a material for the left wall. Softer finishes usually reflect less treble and can shorten the tail in Physical mode. |
| `floorMat` | Floor material | Floor material | Acoustic / Materials | Custom / Concrete / Glass / Wood / Plaster / Carpet / Curtain / Acoustic panel | Custom | Room Simulation with mono input | Choose a material for the floor. Softer finishes usually reflect less treble and can shorten the tail in Physical mode. |
| `ceilingMat` | Ceiling material | Ceiling material | Acoustic / Materials | Custom / Concrete / Glass / Wood / Plaster / Carpet / Curtain / Acoustic panel | Custom | Room Simulation with mono input | Choose a material for the ceiling. Softer finishes usually reflect less treble and can shorten the tail in Physical mode. |

## Proposed sound controls

The prototype combines both positioned room paths into **Room Simulation**. **Diffuse Field** has only the late component. The decay selector uses **Manual** and **Physical**. The old wet percentage is absent. Early and late gains keep their ranges. Late gain and mute now apply in both models.

These five additions exist only in the design study. Solo is temporary monitoring state.

| Working ID | Label | Range | Default | Availability | Purpose |
|---|---|---|---|---|---|
| directDb | Direct sound gain | -60 to 6 dB | 0 dB | Room Simulation with mono input | Adjust the level of the original sound at the source position. Raise it to bring the source forward in the mix. |
| directMute | Mute direct sound | Off / On | On | Room Simulation with mono input | Mute the direct sound while keeping the reflections and tail. Use this when you already have the dry signal in your mix. |
| directSolo | Solo direct sound | Off / On | Off | Room Simulation, component unmuted | Listen to the direct sound on its own to check the source position and level. |
| earlySolo | Solo early reflections | Off / On | Off | Room Simulation, component unmuted | Listen to the early reflections on their own to check their timing, direction and tone. |
| lateSolo | Solo late reverb | Off / On | Off | Room Simulation, component unmuted | Listen to the reverb tail on its own to judge its length and texture. |
