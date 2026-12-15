# SpatVerb

**SpatVerb is an open-source spatial reverb effect for Ambisonic mixing, sound design and electroacoustic composition.** Use it to place dialogue in a room, add depth to an Ambisonic recording or shape a long reverb tail that changes direction and tone as it fades.

SpatVerb accepts mono, stereo and Ambisonic input. **Output is always Ambisonic**, from first to fifth order. For headphones or loudspeakers, monitor through a matching Ambisonic decoder.

[Download v0.13.1 · Prerelease](https://github.com/hectorC/SpatVerb/releases/tag/v0.13.1) · [Installation](docs/install.md) · [User guide](docs/workspaces.md) · [Build from source](docs/build.md) · [Feedback](#feedback)

![SpatVerb showing the direct sound, early reflections and late reverb faders above the decay controls and three frequency-band decay curves](docs/images/spatverb.png)

## Choose a starting point

**Diffuse Field** adds a reverb tail without modelling a particular room. It works with all three input formats. SpatVerb starts in this mode with only the tail audible. Raise **Direct sound** to blend in the original signal.

**Room Simulation** uses a mono source, a listener and six surfaces. Move the source or listener to change the timing and direction of the early reflections. With **Physical** decay, room dimensions and surface materials determine how long the reverb lasts. Choose **Manual** to set the decay time independently.

## Shape the sound

The **Acoustic** and **Creative** workspaces edit the same reverb. Switching between them keeps your settings, so you can start with a room and then change how its tail behaves.

| [Acoustic · Position](docs/images/position.png) | [Creative · Space](docs/images/space.png) |
| --- | --- |
| ![Floor plan with draggable source and listener positions](docs/images/position.png) | ![Spatial Image showing the start direction and Spatial Focus](docs/images/space.png) |
| Solo the early reflections and move the source towards a wall. Listen for changes in timing and direction. | Follow the same **Spatial Image** from Evolution to Space. The amber dot shows the starting direction and the ring marks Spatial Focus. |

Open **Presets** to audition 36 sounds. **Physical** groups 24 presets for film and music. **Experimental** includes 12 presets for sound art. Filter by reverb model and click a sound to try it during playback. [Explore the factory presets](docs/workspaces.md#factory-presets).

Try **Presets → Experimental → Suspended Field**. In **Creative → Evolution**, set **Decay below** to 0.5× and leave **Decay above** at 1×. The midrange decay targets are now 15 seconds below the listener and 30 seconds overhead. Press **Freeze tail** to sustain the sound while you adjust its spatial balance.

## First listen in REAPER

1. Create a 16-channel track and put a mono recording on channel 1. A short spoken phrase or a percussion hit makes the tail easy to hear.
2. Insert **SpatVerb**, followed by a binaural decoder such as **IEM BinauralDecoder**.
3. Keep SpatVerb at its default **third order, ACN/SN3D**. Match the decoder to that format and route only its stereo output to your headphones.
4. Start playback in **Diffuse Field**. Adjust **Decay time** and **Pre-delay**, then raise **Direct sound** to hear the source with the reverb.

Click any underlined parameter name for help. **Find a control** takes you directly to a setting.

## Downloads and compatibility

| Download v0.13.1 | Formats | Build notes |
| --- | --- | --- |
| [Windows x64](https://github.com/hectorC/SpatVerb/releases/download/v0.13.1/SpatVerb-0.13.1-Windows-x64.zip) | VST3 | Unsigned. Tested in REAPER. |
| [macOS 12 or newer](https://github.com/hectorC/SpatVerb/releases/download/v0.13.1/SpatVerb-0.13.1-macOS-universal.zip) | VST3, AU | Universal for Apple Silicon and Intel. Ad-hoc signed, without Apple notarization. |
| [Linux x86-64](https://github.com/hectorC/SpatVerb/releases/download/v0.13.1/SpatVerb-0.13.1-Linux-x86_64.zip) | VST3, LV2 | Built on Ubuntu 22.04. Requires compatible system libraries. |

[Complete source with JUCE](https://github.com/hectorC/SpatVerb/releases/download/v0.13.1/SpatVerb-0.13.1-source.zip) · [SHA-256 checksums](https://github.com/hectorC/SpatVerb/releases/download/v0.13.1/SHA256SUMS.txt) · [All releases](https://github.com/hectorC/SpatVerb/releases)

Choose **VST3** for projects you plan to move between operating systems. Your host needs to support the channel count and routing for your chosen format. LV2 exposes 36 audio inputs and 36 outputs.

### macOS · Remove the quarantine flag in Terminal

If macOS can’t verify the developer, first try **Open Anyway** in **System Settings → Privacy & Security**. See the [macOS installation and approval steps](docs/install.md#macos-on-apple-silicon-or-intel).

If you can’t approve SpatVerb there, use the steps below only for a trusted copy from [SpatVerb releases](https://github.com/hectorC/SpatVerb/releases). If macOS reports malware or a damaged file, stop and check the download. On a managed Mac, ask your administrator for help.

1. Quit your DAW and open **Terminal**.
2. Type `sudo xattr -dr com.apple.quarantine` and **press Space once**. Wait to press Return until you’ve added the plugin path.
3. In Finder, drag the installed **SpatVerb.vst3** or **SpatVerb.component** into Terminal to fill in its path. The command applies recursively, so drag only the individual SpatVerb plugin.
4. Check that the path ends in **SpatVerb.vst3** or **SpatVerb.component**, then press **Return**. If prompted, type your Mac password and press **Return** again. Terminal hides the characters as you type.
5. Repeat for the other format if needed. Reopen your DAW and rescan plugins.

To locate the installed plugin, choose **Go → Go to Folder** in Finder and paste the appropriate path.

| Format | Installed for your account | Installed for all users |
| --- | --- | --- |
| VST3 | `~/Library/Audio/Plug-Ins/VST3/` | `/Library/Audio/Plug-Ins/VST3/` |
| AU | `~/Library/Audio/Plug-Ins/Components/` | `/Library/Audio/Plug-Ins/Components/` |

## Ambisonic routing

| Ambisonic order | 1st | 2nd | 3rd | 4th | 5th |
| --- | ---: | ---: | ---: | ---: | ---: |
| Channels | 4 | 9 | 16 | 25 | 36 |

SpatVerb uses ACN channel ordering with SN3D or N3D normalization. For Ambisonic input, match the order and normalization of the incoming mix, SpatVerb and your decoder.

## Feedback

[Open an issue](https://github.com/hectorC/SpatVerb/issues) with your host, input format, Ambisonic order and decoder. For listening feedback, describe the source sound, the settings you used and what you heard.

## License

SpatVerb’s original source code and documentation are available under the [MIT License](LICENSE). Copyright © 2026 Hector Centeno.

The packaged plugins combine SpatVerb with [JUCE](https://github.com/juce-framework/JUCE/blob/c352e2489000ffeb9e397051377d75eef2efe641/LICENSE.md) and are distributed under [GNU AGPLv3](docs/licenses/AGPL-3.0.txt). Each release provides a separate corresponding source archive containing the exact JUCE source used. See [third-party licenses](docs/build.md#third-party-licenses).
