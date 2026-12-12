# SpatVerb 0.5 · Balanced diffusion

Balanced FIR is always used. On the Decay tab, set Diffusion to **100%** for the two listening references. The design already includes the contribution of the 85% mix used as its starting point. Intermediate values blend it with the unfiltered send, which can introduce colour. Zero bypasses diffusion.

| Listening reference | High decay ratio | Sound to check |
| --- | --- | --- |
| D, new default | 0.42 | Faster high-frequency decay |
| B | 0.65 | More sustained treble |

The same 1.8 s decay, 1.10 low ratio, 32 lines, 15% movement and 0.15 Hz rate are used for both. For an 8, 15 or 30 second midband decay, enable Extended decay and set Decay RT60 to 2, 3.75 or 7.5 seconds. The ratios describe the limiting bands of the feedback filters. Actual octave decay times vary.

The 0.5.0 diffuser selector has been removed. A saved setting for that selector is ignored. Reused test projects may recall their own diffusion amount and decay ratios. Clear the tail between isolated comparisons.

## Engine and tests

The common 25 ms FIR acts on the late send and the HOA directional onset. It leaves geometric early reflections and the direct signal alone. The response is designed during preparation at the current sample rate using the original tap pattern, 90 iterations of magnitude flattening and a tapered time constraint. At 48 kHz this is the 1,200-sample design used in B and D. Each ACN channel uses the same filter. The first 64 coefficients run directly. Subsequent 64-sample partitions use overlap-add with no added host latency or allocation during processing.

- Run `python tools/balanced.py` after building the headless target. This compares the streaming implementation against independent offline convolution of mono and 16-channel input at 48 kHz, including partial diffusion and two block sizes.
- CTest checks onset, unit energy, channel ratios, clearing and maximum pre-delay at 44.1, 48, 96 and 192 kHz. The editor test checks defaults and state recall.
- [Streaming comparison](../results/v5/balanced.txt) and [48 kHz timing](../results/v5/profile.csv). On this machine with 128-sample buffers, one 32-line instance took 0.060 ms mono and 0.254 ms HOA at the 99th percentile. Eight sequential 64-line HOA instances exceeded the 2.67 ms budget at 3.16 ms. The profiling signal excites all 16 ACN inputs. These DSP measurements exclude DAW and decoder processing.
