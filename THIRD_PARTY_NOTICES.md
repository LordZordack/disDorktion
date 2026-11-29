# Third-party notices

DisDorktion's original code and documentation are available under [AGPL-3.0-only](LICENSE).
Third-party material retains its original terms.

## Windows VST3 and installer

- JUCE 8.0.14 modules are used under the AGPLv3 option. The [pinned JUCE license and dependency inventory](https://github.com/juce-framework/JUCE/blob/2cdfca8feb300fb424002ba2c2751569e5bacb64/LICENSE.md) identifies the licenses of its bundled components.
- The Steinberg VST 3 SDK bundled with JUCE is under the MIT License. The installer includes its copyright and license text.
- The installer also carries the upstream notices for FLAC, Ogg Vorbis, libjpeg, libpng, zlib, HarfBuzz, and SheenBidi. The installed copies are under the VST3 bundle's `Contents/Resources/DisDorktion-Licenses` directory.
- The installer is generated with [NSIS 3.13](https://sourceforge.net/projects/nsis/files/NSIS%203/3.13/). Its upstream `COPYING` file accompanies the installed package.
- The maintainer confirmed redistribution permission for the interface artwork in [references](references/). The artwork retains its own terms.

## Development

- Catch2 3.15.1 is used for tests and is under the [Boost Software License 1.0](https://github.com/catchorg/Catch2/blob/bcfb10e498df3e2ed8f814b3e4b689b9a85608ab/LICENSE.txt).
