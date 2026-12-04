# VOCALIS v0.2.0-preview.20261204

Engineering preview for native Linux x86-64 CLAP hosts. Human listening remains pending.

- **Rider 1.0.1** · Dialogue gain riding with optional stereo Music input and Write automation.
- **Voice 1.0.1** · Voice processing with dynamics, tone and selectable effects.
- **Clean 0.1.1** · Noise reduction with 1,024-sample latency.
- **Playlist 2.0.0** · Automatic programme balancing with independent linked peak protection and fixed sample-rate-dependent latency.
- **Click 0.1.1** · Click and plosive repair with one-sample latency.
- **Hum 0.1.1** · Hum reduction with scan, linked harmonics and high-pass filtering.
- **Clip 0.1.1** · Clipped-audio restoration with independent or linked positive and negative thresholds.

## Install and verify

1. Verify the downloaded archive against the adjacent `SHA256SUMS`. Extract the archive.
2. Close host sessions using the selected plugins. Back up their existing `.clap` files and any installer ownership metadata.
3. Copy the desired file or files from `CLAP/` into `~/.clap/` or a CLAP scan directory supported by your host. Set file mode 755 if the extraction program removed it. Keep one binary per plugin ID in scanned paths.
4. Rescan the host. In SoundCraft 0.21.0, open the custom X11 editor and confirm normal playback. The test environment uses floating-point CLAP audio and a 64-bit Linux system.

## Remove or roll back

Close hosts using the affected plugin. Remove only the exact release files whose installed hashes match the manifest, or replace them with the backup files and restore any ownership metadata. Rescan and verify the older versions. Saved projects retain their IDs but may render differently when switching DSP versions.

## Compatibility and release history

Playlist 2.0.0 separates requested, permitted and applied rider gain. Its linked active peak stage and dry bypass have different peak behaviour. At 48 kHz it reports 447 samples of delay, including in bypass. Clean retains 1,024 samples of latency. Hum's corrected filter and scan can change older renders. Clip's synchronized linked controls apply incoming events at their CLAP offsets while the restoration algorithm retains its block-local analysis. SoundCraft authored automation playback was checked. Host recording of plugin gestures into an automation lane varies. Physical audio-interface performance and human listening remain outside this preview.

The bundle contains 7 plugins. Applicable licences and notices are in `LICENSES/`. Obtain the matching `VOCALIS-v0.2.0-preview.20261204-Corresponding-Source.tar.gz` from the same release directory. It contains the application and JUCE build sources. System runtime libraries are dynamically linked and supplied by the Linux installation.
