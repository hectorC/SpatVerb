# SpatVerb 0.12a · Acoustic / Decay

[Open the visual comparison](index.html) · [Self-contained offline copy](../../results/v12a/SpatVerb-0.12a.html)

Use **1**, **2** or **3** to switch designs. The **100%** button shows the editor at its 980 × 780 design size. **Fit** returns to the available space. Try each design on the same display at the same scale.

| View | What to compare |
| --- | --- |
| [A · Studio](../../results/v12a/studio.png) | Follow the three decay curves and check whether the faders and numeric fields are easy to scan. |
| [B · Spatial](../../results/v12a/spatial.png) | Compare the low, mid and high ridges in the larger plot. Try making the treble decay longer than the bass. |
| [C · Instrument](../../results/v12a/instrument.png) | Adjust the large decay dial, then make small changes to the five smaller dials. Check the labels at normal viewing distance. |

## Shared example

All three open on Room Simulation with Manual decay, Channel 1 input and third-order ACN/SN3D output. The example uses 2.40 seconds of midrange decay, 1.25× bass and 0.50× treble. These give 3.00, 2.40 and 1.20 second targets. It is a review example and does not change the plugin defaults.

- Drag sliders horizontally and knobs vertically or horizontally. Hold Shift for finer adjustment. Use the arrow keys on a focused control.
- Click underlined labels to see help. Try the component mutes, solos, ×4 and Freeze states. The undo arrow reverses the last edit.
- Double-click a control for its factory value. **Reset** above the editor restores the complete review example across designs.
- Only the Acoustic / Decay screen is implemented. Routing, other sections, presets and the plugin's own A/B buttons are shown for layout review. The letters above the editor select the three visual concepts.

The numeric RT60 targets follow the editor's manual ratios and bounds. The plots illustrate those targets. The intermediate ridges in Spatial and the pulse pattern in Instrument are stylised. The meters use fixed example readings. This page has no audio connection.

## Reproduce the comparison

Open the local page in a recent Chromium browser. It uses the project's shared parameter catalogue and requires no server or external assets. Run `python tools/check_visual.py` from the project root to test the page and generate the standalone HTML and three PNGs in `results/v12a`.

## Instrument C in the native editor

[Compare the native editor with the browser reference](native.html). At 100% both captures are 980 × 780. Use Space to switch between them. The other scales are independently rendered native snapshots. Turning off Actual pixels fits the captures to the window and may soften the text.

Run the built editor_check executable from the repository root with results/v12c as its argument after creating that directory. The snapshots use the same editor component as the VST3, including the [embedded fonts](../../plugin/fonts/README.md). They do not test the display scaling applied by a DAW or Windows. Inspect the live editor in the host at the monitor's normal scaling as a separate check.

The graph illustrates the current three decay targets and onset settings. Its vertical texture is decorative. The meters show signal peaks and read −∞ with silent input and output.
