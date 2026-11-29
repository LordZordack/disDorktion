# Building

## Windows VST3 installer

Configure and build the Release VST3 with the VS2026 installer presets.
Installer builds link the MSVC runtime statically.
Then package the bundle from a PowerShell session that permits local scripts.
Pass the JUCE source directory used for the build, which is normally
`build/windows-vs2026-installer/_deps/juce-src` unless you configured
`DISDORKTION_JUCE_SOURCE_DIR`.

```powershell
cmake --preset windows-vs2026-installer
cmake --build --preset windows-vs2026-installer-release
./packaging/windows/Build-Installer.ps1 -Bundle build/windows-vs2026-installer/DisDorktion_artefacts/Release/VST3/DisDorktion.vst3 -JuceSource build/windows-vs2026-installer/_deps/juce-src -OutputDirectory build/release
```

The packaging script downloads the pinned NSIS compiler and checks its SHA-256
before use. The bundle manifest and installer use the CMake project version.
The setup file keeps a stable name for the latest-release URL.

For a public release, tag the verified `main` commit with
`v<project version>`. Dispatch **Package Windows VST3 installer** from that
tag. The workflow builds the tagged source, checks install, upgrade, and
uninstall on a fresh runner, and uploads the setup executable, SHA-256 file,
and source archive. The source archive includes the exact JUCE revision in
`JUCE/`. To build from that archive, configure with
`-DDISDORKTION_JUCE_SOURCE_DIR="$PWD/JUCE"`.

Attach the three artifacts to a GitHub Release draft for the same tag.
Validate installation and discovery in a VST3 host on a clean Windows x64
machine and record the Windows and host versions in the release notes.
Check the upgrade and uninstall paths with a user preset present. After
publication, verify the download and checksum from a signed-out session.

Catch discovers tests at test time for the selected configuration. This keeps
VS multi-configuration builds from reusing a Debug test list for the Release
preset, or vice versa. Build the selected configuration before running its
CTest preset; `ctest --preset windows-vs2026-release -N -V` shows the resolved
executable paths without running tests.

Issue #17 adds `disdorktion_comb_measurements` and `disdorktion_comb_benchmark`.
Both are available in full and DSP-only builds. After a Release build, capture
and independently audit into fresh destinations:

```powershell
./build/windows-vs2026/Release/disdorktion_comb_measurements.exe ./renders/comb-measurements-001
uv run --no-project --python 3.12 scripts/validate_comb_measurements.py ./renders/comb-measurements-001 --executable ./build/windows-vs2026/Release/disdorktion_comb_measurements.exe --output ./renders/comb-measurements-001-audit.json
uv run --no-project --python 3.12 tests/test_comb_validator.py -v
```

Create the parent directory first. Measurement captures include long tails and
can consume hundreds of MB. The script checks raw hashes, analytical transfer,
independent recurrence and automation, and source/executable provenance. It
also audits CPU collector directories. See [performance](PERFORMANCE.md) for
CPU procedures and [comb status](okf/notes/resonant_comb_validation.md) for gates.

The output section uses the shared `DisDorktionAudition` and
`disdorktion_render` targets. Its numerical/listening fixtures use
`disdorktion_output_measurements`; its isolated CPU collector is
`disdorktion_output_benchmark`. Use Release for CPU measurements. Both tools
also build under DSP-only presets. See
[output qualification](okf/notes/output_section_validation.md).

## Requirements and pinned dependencies

- CMake 4.2 or newer. CI pins the official CMake 4.2.8 Windows x64 archive; its SHA-256 is `d33720a4e03114ae7c964c184e88f68a640be419f973bf4fb685f0900d1864ee` (also recorded in [`cmake/tools-lock.json`](../cmake/tools-lock.json)).
- Visual Studio 2026 with the x64 C++ workload for local builds.
- Visual Studio 2022 with the v143 toolset for CI.
- JUCE 8.0.14, commit `2cdfca8feb300fb424002ba2c2751569e5bacb64`.
- Catch2 3.15.1, commit `bcfb10e498df3e2ed8f814b3e4b689b9a85608ab`.

The checked-out dependency sources under `.tools/deps/` can serve as a local cache. A clean configure fetches pinned dependencies if they are not cached. JUCE configuration builds `juceaide` as part of its normal CMake setup.

JUCE modules are available under the [AGPLv3](https://www.gnu.org/licenses/agpl-3.0.en.html) or the [commercial JUCE 8 license](https://juce.com/legal/juce-8-licence/); the pinned source's [LICENSE.md](https://github.com/juce-framework/JUCE/blob/2cdfca8feb300fb424002ba2c2751569e5bacb64/LICENSE.md) documents the available routes. Catch2 is under the [Boost Software License 1.0](https://www.boost.org/LICENSE_1_0.txt), as stated in its pinned [LICENSE.txt](https://github.com/catchorg/Catch2/blob/bcfb10e498df3e2ed8f814b3e4b689b9a85608ab/LICENSE.txt).

## Presets and commands

Configure a full plugin build, then build and run its tests by configuration:

```powershell
cmake --preset windows-vs2026
cmake --build --preset windows-vs2026-debug
ctest --preset windows-vs2026-debug --output-on-failure --no-tests=error
cmake --build --preset windows-vs2026-release
ctest --preset windows-vs2026-release --output-on-failure --no-tests=error
```

For the Visual Studio 2022 / v143 toolchain used by CI, substitute `windows-vs2022` for `windows-vs2026` in each command. The DSP-only Release preset is available for both toolchains:

```powershell
cmake --preset windows-vs2026-dsp-only
cmake --build --preset windows-vs2026-dsp-only-release
ctest --preset windows-vs2026-dsp-only-release --output-on-failure --no-tests=error
```

Replace `vs2026` with `vs2022` to use the CI toolchain. DSP-only presets omit the plugin, adapter, and audition GUI targets; they retain the shared harness, offline renderer, and headless harness tests.

`DISDORKTION_BUILD_AUDITION_APP` defaults to `DISDORKTION_BUILD_PLUGIN`. DSP-only presets explicitly set it to `OFF`. For custom configurations, disable both options to build without the audition GUI or plugin. The headless harness links JUCE DSP/audio-format dependencies; audio-device and GUI dependencies belong to audition targets.

### Offline dependency sources

To configure without fetching JUCE, point CMake at a local JUCE source tree and provide a local Catch2 checkout at the pinned revision:

```powershell
cmake --preset windows-vs2026 `
  -DDISDORKTION_JUCE_SOURCE_DIR=C:/path/JUCE `
  -DFETCHCONTENT_SOURCE_DIR_CATCH2=C:/path/Catch2
git -C C:/path/JUCE rev-parse HEAD
git -C C:/path/Catch2 rev-parse HEAD
```

The reported revisions must match the pinned commits above. Archive extracts do not contain Git metadata, so `git rev-parse HEAD` cannot verify an archive; use a checkout when verifying the revision. The configure still needs JUCE's normal `juceaide` build tools to be available or buildable from the local JUCE tree.

If a failed configure leaves empty compiler flags in the build directory, reconfigure with `cmake --fresh --preset <configure-preset>` (and repeat any dependency override arguments). Do not change toolsets blindly; first confirm the intended Visual Studio installation and generator.

## Build outputs

The middle candidate uses the existing audition app and `disdorktion_render`
targets. Q1 comparison executables remain `disdorktion_middle_measurements`
and `disdorktion_middle_listening`; use the Release build for CPU measurements.
See [middle qualification](okf/notes/middle_section_validation.md) for current
checks and open listening/quality gates.

For the full plugin presets, expected outputs include:

```text
build/<configure-preset>/{Debug,Release}/disdorktion_dsp_tests.exe
build/<configure-preset>/{Debug,Release}/disdorktion_realtime_tests.exe
build/<configure-preset>/{Debug,Release}/disdorktion_adapter_tests.exe
build/<configure-preset>/{Debug,Release}/disdorktion_reference_gain_benchmark.exe
build/<configure-preset>/{Debug,Release}/disdorktion_gain_benchmark.exe
build/<configure-preset>/{Debug,Release}/disdorktion_render.exe
build/<configure-preset>/{Debug,Release}/disdorktion_gain_transitions.exe
build/<configure-preset>/{Debug,Release}/disdorktion_bit_crusher_measurements.exe
build/<configure-preset>/{Debug,Release}/disdorktion_bit_crusher_benchmark.exe
build/<configure-preset>/{Debug,Release}/disdorktion_tanh_saturation_measurements.exe
build/<configure-preset>/{Debug,Release}/disdorktion_tanh_saturation_benchmark.exe
build/<configure-preset>/{Debug,Release}/disdorktion_harness_tests.exe
build/<configure-preset>/{Debug,Release}/disdorktion_harness_realtime_tests.exe
build/<configure-preset>/{Debug,Release}/disdorktion_audition_tests.exe
build/<configure-preset>/DisDorktionAudition_artefacts/{Debug,Release}/DisDorktion Audition.exe
build/<configure-preset>/DisDorktion_artefacts/{Debug,Release}/VST3/DisDorktion.vst3
build/<configure-preset>/DisDorktion_artefacts/{Debug,Release}/Standalone/DisDorktion.exe
```

The VST3 bundle may contain the plugin binary below its platform-specific `Contents` directory. DSP-only builds omit adapter/audition-device tests and plugin/GUI artifacts. `DisDorktion.exe` is the generated plugin Standalone wrapper; `DisDorktion Audition.exe` supplies sources, monitoring, experiment persistence, and rendering. See the [harness guide](AUDITION_HARNESS.md).

## Observed configuration status

The local configure completed with Visual Studio Community 18.8.2, MSVC 19.51.36252.0 (tool path 14.51.36231), Windows SDK 10.0.26100.0, and CMake 4.3.1-msvc1. Full Debug and Release builds succeeded, with 16/16 CTest cases passing in each configuration. The independent DSP-only Release build succeeded with 10/10 cases passing. VST3 and Standalone binaries were checked in both configurations. See the [validation record](okf/notes/foundation_validation.md) for scope and limitations.

CI uses Visual Studio 2022 / v143 and pinned CMake 4.2.8. For architecture, processing requirements, and proposed performance budgets, see the [DSP contract](DSP_CONTRACT.md) and [performance procedure](PERFORMANCE.md).

The counts above describe the merged F1 foundation. Issue #3 publication verification passed 47/47 CTest cases in each full Debug and Release configuration and 35/35 in independent DSP-only Release, including generated playback completion/replay. Full audition, renderer, VST3, and plugin Standalone targets built; the headless project sources excluded GUI/audio-device modules. Five generated examples each rendered exactly 48,000 frames through the CLI. See [harness validation](okf/notes/harness_validation.md) for evidence scope, the app startup/close smoke, user-confirmed playback completion, and outstanding manual checks. Local VS2026 results do not establish hosted VS2022 results.

Issue #4 local verification passed 71/71 tests in full Debug and Release, and
49/49 in independent DSP-only Release. See [gain validation](okf/notes/gain_validation.md)
for coverage and the pending listening, host and AC performance checks.

Issue #5 local VS2026 verification passed 86/86 tests in full Debug (4.11 s),
86/86 in full Release (2.33 s), and 63/63 in independent DSP-only Release
(1.64 s); all requested builds succeeded. VS2022 CI was not run. Render and
listening evidence, plus outstanding GUI/CPU checks, are recorded in the
[bit crusher validation note](okf/notes/bit_crusher_validation.md).
These counts predate the expressive-control extension. Extension VS2026 builds,
full Debug/Release tests, and headless Release tests also passed; see the
[validation note](okf/notes/bit_crusher_validation.md). VS2022 CI remains
unrun.
