# SpatVerb

**SpatVerb is an open-source spatial reverb effect for Ambisonic mixing, sound design and electroacoustic composition.** Use it to place dialogue in a room, add depth to an Ambisonic recording or shape a long reverb tail that changes direction and tone as it fades.

The VST3 plugin accepts mono, stereo and Ambisonic input. **Output is always Ambisonic**, from first to fifth order. For headphones or loudspeakers, monitor through a matching Ambisonic decoder.

[Build and install the Windows VST3](docs/build.md) · [User guide](docs/workspaces.md) · [Feedback](#feedback)

![SpatVerb showing the direct sound, early reflections and late reverb faders above the decay controls and three frequency-band decay curves](docs/images/spatverb.png)

## Choose a starting point

**Diffuse Field** adds a reverb tail without modelling a particular room. It works with all three input formats. SpatVerb starts in this mode with only the tail audible. Raise **Direct sound** to blend in the original signal.

**Room Simulation** uses a mono source, a listener and six surfaces. Move the source or listener to change the timing and direction of the early reflections. With **Physical** decay, room dimensions and surface materials determine how long the reverb lasts. Choose **Manual** to set the decay time independently.

## Shape the sound

The **Acoustic** and **Creative** workspaces edit the same reverb. Switching between them keeps your settings, so you can start with a room and then change how its tail behaves.

| [Acoustic · Position](docs/images/position.png) | [Creative · Space](docs/images/space.png) |
| --- | --- |
| ![Floor plan with draggable source and listener positions](docs/images/position.png) | ![Directional balance display with focus and rotation controls](docs/images/space.png) |
| Solo the early reflections and move the source towards a wall. Listen for changes in timing and direction. | Focus the reverb to one side and rotate it around the listener. Adjust how much comes from above or below. |

Try **Presets → Suspended Field** with Manual decay. In **Creative → Evolution**, set **Decay below** to 0.5× and leave **Decay above** at 1×. The midrange decay targets are now 15 seconds below the listener and 30 seconds overhead. Press **Freeze tail** to sustain the sound while you adjust its spatial balance.

## First listen in REAPER

1. Create a 16-channel track and put a mono recording on channel 1. A short spoken phrase or a percussion hit makes the tail easy to hear.
2. Insert **SpatVerb**, followed by a binaural decoder such as **IEM BinauralDecoder**.
3. Keep SpatVerb at its default **third order, ACN/SN3D**. Match the decoder to that format and route only its stereo output to your headphones.
4. Start playback in **Diffuse Field**. Adjust **Decay time** and **Pre-delay**, then raise **Direct sound** to hear the source with the reverb.

Click any underlined parameter name for help. **Find a control** takes you directly to a setting.

## Compatibility

SpatVerb 0.12.1 is available as source code. The current build targets **Windows x64 VST3** and has been tested in REAPER.

| Ambisonic order | 1st | 2nd | 3rd | 4th | 5th |
| --- | ---: | ---: | ---: | ---: | ---: |
| Channels | 4 | 9 | 16 | 25 | 36 |

SpatVerb uses ACN channel ordering with SN3D or N3D normalization. For Ambisonic input, match the order and normalization of the incoming mix, SpatVerb and your decoder.

## Feedback

[Open an issue](https://github.com/hectorC/SpatVerb/issues) with your host, input format, Ambisonic order and decoder. For listening feedback, describe the source sound, the settings you used and what you heard.

## License

SpatVerb’s original source code and documentation are available under the [MIT License](LICENSE). Copyright © 2026 Hector Centeno.

The VST3 build also uses [JUCE](https://github.com/juce-framework/JUCE/blob/c352e2489000ffeb9e397051377d75eef2efe641/LICENSE.md), which offers AGPLv3 and commercial licensing options. See the [third-party licenses](docs/build.md#third-party-licenses) before redistributing a compiled plugin.
