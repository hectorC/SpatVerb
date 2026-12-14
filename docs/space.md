> Historical notes for v0.3. For the current Space controls, see [Spatial Focus](workspaces.md#spatial-focus).

# SpatVerb 0.3.0 · Space

[Open the headphone comparisons](../results/v3/listen.html) · [View the editor](../results/v3/space.png)

Select **Return** for routing, trims and mutes, **Decay** for the reverb network controls, and **Space** for the wet field. The Network selector remains visible on every page. At small window sizes, scroll within the controls. Type values in the boxes at the right or double-click a slider to return it to its default.

## First experiment

1. Choose Surround Hall and press Reset space. Send a short sound into the reverb. Engage Freeze while there is still a strong tail.
2. Turn Directional bias up to 85% and set Azimuth to +90°. The return should lean left. Sweep Wet yaw through +180° to move that energy to the right.
3. Press Reset space. Compare Lower / upper at +80% and −80%. Compare Horizon / poles at −100% and +100% separately.
4. Turn on Vertical colour. Set Upper highs to +3 dB and Lower highs to −9 dB. Switch colour off and on to compare. Use broadband material and leave headroom.
5. Release Freeze. Reset space returns all twelve spatial parameters to neutral. Room presets leave Space intact. To reproduce the original reference, use Neutral Test and Reset space together.

## Signal order

The FDN and optional HOA directional onset feed the spatial stage in N3D. First the angular weighting is applied, then the colour and finally the rotation. Output normalization and wet level follow. The ACN test signal bypasses this entire stage. Use an actual audio input to test shaping.

| Control | Effect |
|---|---|
| Envelopment | 100% leaves the full field available. At 0% the gain pattern favours the front. It does not collapse to a point. |
| Directional bias | Aim a broad lobe with azimuth and elevation. Positive angles point left and up. At zero bias the aiming angles have no effect. |
| Lower / upper | Negative values favour the floor, positive values favour the ceiling. |
| Horizon / poles | Negative emphasizes the horizontal plane. Positive emphasizes both vertical ends. |
| Vertical colour | Optional first-order high shelf with a 2.5 kHz crossover. Separate upper and lower settings range from −12 to +6 dB. Gains blend continuously with elevation. This colours the output without changing the feedback decay. |
| Wet yaw, pitch and roll | Active field rotation. Roll first takes left toward up, then pitch takes front toward up, then yaw takes front toward left. Each axis follows the shortest path across ±180°. |

The mask combines the frontal, directional and height vectors before limiting the combined strength. Opposing settings can cancel. The projection has limited angular resolution, especially at first order. Positive shelf settings can increase output level. A 7.1.4 layout cannot reproduce a discrete lower layer. Headphone height perception depends on the decoder and listener.

## Engineering and test record

The new stage in spatial/Shape.h uses N3D projections computed at prepare time on 50 directions. It normalizes the mask matrix for equal average power under isotropic excitation. Only the angular mask is compensated. There is no programme-dependent automatic gain. Rotation uses fixed basis changes and per-order sine/cosine pairs. Gains and angles transition over 80 ms. A colour switch bypasses both shelf settings. No changes were made to diffusion, network delays or decay tuning. The metallic character identified in 0.2 is still under investigation.

- Windows x64 Release, MSVC, JUCE 8.0.11, VST3. Module SHA-256 11D08E3BA77B3CB6B6F5DE8002761C1F3C5FE8506E1F7746FF77914BF87AB31D. [pluginval strictness 10](../results/v3/pluginval.txt) passed. The build remains local and unsigned.
- CTest passed for the headless library and plugin editor. tests/space.h checks first- and third-order direction, per-order energy during automation, angular wrap, mask normalization, shelf behaviour, bypass, safe arrival and unchanged network energy. The editor test switches tabs, changes yaw, resets and recalls it.
- [REAPER 7.86 results](../results/v3/host.json) include 0.1 and 0.2 session fixtures, current schema 3, first- and third-order inputs, EAR HOA identity, IEM and SPARTA. The spatial preset with all layers active matched the headless renderer to within 6e−8 full scale. A recall of the 0.2 project matched the new neutral render bit for bit. The IEM left-minus-right RMS difference was +1.89 dB with left bias, −1.75 dB with right bias and −1.84 dB after rotating left bias by 180°.
- [Field measurements](../results/v3/field.json) use 2,048 independent spherical directions and late N3D covariance from 100–1,000 ms at 48 kHz. The largest mean power difference for the tested colour-off masks was 0.062 dB. Plots in the listening page describe the impulse response before decoding. Headphone clips use matched RMS and synthetic input. They are separate from the energy measurements.
- Running tools/space.py with the previous probe path as its first argument also verified sample-identical neutral impulse and orbit output against the 0.2.1 engine at both orders. With spatial controls active, 127- and 2,048-frame blocks gave identical orbit renders.
- [Core timings](../results/v3/profile.csv) on the i9-14900HX at 48 kHz / 128 frames with all spatial layers active gave single-instance p99 times of 0.164 ms for 32-line mono and 0.169 ms for 32-line HOA. The worst block for eight serial 64-line HOA instances took 2.81 ms, over the 2.67 ms deadline. These are core measurements. DAW and decoder overhead are additional.

Still open are physical multichannel listening, full EAR Scene and head-tracking verification, and long session dropout testing. The supported output orders remain 1 and 3. The vertical shelves do not simulate independent upper and lower decay times.
