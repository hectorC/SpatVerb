# Installing SpatVerb in REAPER

SpatVerb is a spatial reverb effect. Use VST3 for shared REAPER projects across platforms. macOS also includes Audio Units (AU) and Linux includes LV2. Download the ZIP for your operating system. If you downloaded a GitHub Actions artifact, extract the outer ZIP first, then extract the platform ZIP inside. Keep the entire **SpatVerb.vst3** folder together. On macOS it looks like a single file.

Close REAPER before installing. Keep only one copy of the plugin in the folders REAPER scans. If you are updating an older version, move it outside the scan paths first.

## Windows x64

Copy **SpatVerb.vst3** to `%LOCALAPPDATA%\Programs\Common\VST3\` for your account, or to `C:\Program Files\Common Files\VST3\` for all users. Check the VST scan paths in REAPER. This test build is unsigned.

## macOS on Apple Silicon or Intel

This universal test build targets macOS 12 and later. It has an ad-hoc signature. It has no Apple Developer ID signature or notarization, so installation can require local approval.

1. In Finder choose **Go → Go to Folder** and enter `~/Library/Audio/Plug-Ins/VST3/`. Create the VST3 folder if needed.
2. Copy **SpatVerb.vst3** there. For AU, copy **SpatVerb.component** into `~/Library/Audio/Plug-Ins/Components/`. You can install either format or both. Start REAPER and let it scan.
3. If macOS says it cannot verify the developer, check **System Settings → Privacy & Security** for a message naming SpatVerb. On older systems look in **System Preferences → Security & Privacy**. If you trust this specific download and macOS offers **Open Anyway**, approve only SpatVerb.
4. In REAPER open **Preferences → Plug-ins → VST**. Rescan failed VST plugins. For AU, restart REAPER after approval. Search the FX browser for **SpatVerb**.

If your university manages the Mac, the approval option may be unavailable. Ask IT to review the plugin. Leave system security enabled. If macOS reports malware or a damaged file, stop and check the download.

[Apple’s guidance on opening downloaded software](https://support.apple.com/en-us/102445)

## Linux x86-64

The binary is built on Ubuntu 22.04. It requires compatible system libraries and a graphical desktop. Copy **SpatVerb.vst3** to `~/.vst3/`. For LV2, copy **SpatVerb.lv2** to `~/.lv2/`. Check that your archive utility preserved the executable permissions. Other distributions and older systems may require a local build.

## First sound

Insert SpatVerb on a 16-channel track with a mono source on channel 1. Insert a third-order ACN/SN3D Ambisonic decoder after it. Use a binaural decoder for headphones and route only the decoded stereo signal to them. SpatVerb starts with the tail alone. Raise **Direct sound** to hear the original alongside the reverb.

For a class test, confirm that the plugin appears in the FX browser, opens its editor, plays through the decoder and recalls its settings after saving and reopening the project. Record your OS version, processor type, REAPER version and any scan warning when reporting a problem.
