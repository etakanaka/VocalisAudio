# License scope for the Linux CLAP preview

The historical VocalisAudio repository and its Linux VST3 release retain their existing licensing and notices. The GPLv3 text at repository root remains in place. The seven standalone Linux CLAP projects in this directory retain their per-project AGPL-3.0-or-later grants. The build and distribution treat these sources as separate from the historical VST3 implementations.

GPLv3 section 13 permits linking or combining covered work with AGPLv3 work under the stated conditions. Each component's grant continues to apply to its part. This permission does not relicense the historical releases or allow removal of AGPL obligations. The CLAP preview ships its corresponding source under its applicable terms.

| Component | Applicable terms and materials |
|---|---|
| Rider, Voice, Clean, Playlist, Click, Hum and Clip | Each project's LICENSE.md and source notices. Preserve copyright, provenance and warranty notices. |
| JUCE module and build source | JUCE is used under its AGPLv3 option at commit 454fe891acc8204f99f4ef1e3a28c84b1a4da145. The JUCE licence, inventories and applicable per-file notices accompany the source. |
| CLAP SDK, clap-helpers and clap-juce-extensions | MIT notices in each vendored CLAP tree, including local wrapper changes. |
| Fonts and other bundled assets | Retained Liberation Sans and DejaVu notices in their font directories. Additional JUCE dependencies retain their per-file notices and SPDX inventory. |
| Linux runtime dependencies | Standard system libraries needed by the ELF modules are installed by the Linux distribution. The binary archives do not include copies of those libraries. |

For downloadable binary ZIPs, provide the matching Corresponding Source tarball through the same release location with equivalent access under AGPLv3 section 6(d). Include the checksum file, installation and rollback notes, and the applicable notices with the binary assets. The branch contains the corresponding build sources and a checksum list for the independently verified release archives. See [BUILD.md](BUILD.md), [SHA256SUMS](SHA256SUMS) and [PROVENANCE.json](PROVENANCE.json).

The historical GPLv3 licence text is [at repository root](../LICENSE). The project AGPLv3 licence text is available in [each project](VocalisPlaylist/LICENSE.md) and the JUCE notices are in [JUCE](JUCE/LICENSE.md) and [its SPDX inventory](JUCE/JUCE.spdx.json).
