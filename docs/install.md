# Installing SpatVerb

Download the ZIP for your operating system from [SpatVerb releases](https://github.com/hectorC/SpatVerb/releases) and extract it. Each package includes the VST3 effect. The macOS package also includes an Audio Unit (AU), and the Linux package includes LV2.

Choose a format supported by your host. For projects shared across operating systems, use VST3 throughout. Your host needs to support multichannel routing and an Ambisonic decoder. A stereo-only effects slot cannot carry the output. The LV2 plugin has 36 audio inputs and 36 audio outputs.

Quit your host before installing. Copy the entire plugin folder, including its contents. On macOS each bundle looks like a single file. Keep one copy of each format in the folders your host scans.

## Windows x64

Copy **SpatVerb.vst3** to `%LOCALAPPDATA%\Programs\Common\VST3\` for your account, or to `C:\Program Files\Common Files\VST3\` for all users. Check that your host scans the chosen folder. This test build is unsigned.

## macOS on Apple Silicon or Intel

This universal test build targets macOS 12 and later. It has an ad-hoc signature. It has no Apple Developer ID signature or notarization, so installation can require local approval.

1. In Finder choose **Go → Go to Folder** and enter `~/Library/Audio/Plug-Ins/VST3/`. Create the VST3 folder if needed.
2. Copy **SpatVerb.vst3** there. For AU, copy **SpatVerb.component** into `~/Library/Audio/Plug-Ins/Components/`. You can install either format or both. Reopen your host and let it scan.
3. If macOS says it cannot verify the developer, check **System Settings → Privacy & Security** for a message naming SpatVerb. On older systems look in **System Preferences → Security & Privacy**. If you trust this specific download and macOS offers **Open Anyway**, approve only SpatVerb.
4. Restart your host after approval and rescan. In REAPER, open **Preferences → Plug-ins → VST** to rescan failed VST plugins. Search the effects list for **SpatVerb**.

On a managed Mac, you may need your administrator to approve the plugin. Leave system security enabled. If macOS reports malware or a damaged file, stop and check the download.

[Apple’s guidance on opening downloaded software](https://support.apple.com/en-us/102445)

## Linux x86-64

The binary is built on Ubuntu 22.04. It requires compatible system libraries and a graphical desktop. Copy **SpatVerb.vst3** to `~/.vst3/`. For LV2, copy **SpatVerb.lv2** to `~/.lv2/`. Check that your archive utility preserved the executable permissions. Other distributions and older systems may require a local build.

## First sound

After installation, rescan your plugins and look for **SpatVerb** in your host’s effects list. The default output is third-order Ambisonics (16 channels). In REAPER, create a 16-channel track with a mono source on channel 1. Insert SpatVerb followed by a third-order ACN/SN3D decoder. For headphones, use a binaural decoder and route only its stereo output to your headphones.

SpatVerb starts with the reverb tail alone. Raise **Direct sound** to hear the original alongside the reverb.

If you run into a problem, [report it on GitHub](https://github.com/hectorC/SpatVerb/issues). Include your operating system, processor, host version, plugin format, channel layout and any scan warnings.
