# DisDorktion

<p align="center">
  <img src="references/three_quarter.png" alt="DisDorktion faceplate, three-quarter view" width="32%" />
  <img src="references/front.png" alt="DisDorktion faceplate, front view" width="32%" />
  <img src="references/three_quarter_left.png" alt="DisDorktion faceplate, left three-quarter view" width="32%" />
</p>

DisDorktion is a three-stage distortion effect by **LordZordack**. Use it to add digital grit with bit crushing, build harmonics with saturation and wavefolding, and shape the result with resonant filtering.

## Install on Windows

1. On Windows 11 x64, download `DisDorktion-Windows-x64-Setup.exe` when available. [GitHub Releases](https://github.com/LordZordack/disDorktion/releases)
2. Close your DAW, run setup, and approve the administrator prompt. Setup installs the plugin in the system VST3 folder.
3. Reopen your 64-bit VST3 host, rescan plugins if needed, and add **DisDorktion** as an audio effect on a track.

The release page includes the SHA-256 checksum and matching source archive for the unsigned installer. To update, close the DAW and run the new installer. To remove the plugin, open **Settings → Apps → Installed apps** and uninstall **DisDorktion (VST3)**. Both operations preserve user presets.

## Get started

1. Play a loop and click the preset display at the lower left. Choose **Factory presets → Subtle Warmth** for saturation or **Crunch** for a grittier sound.
2. Lower **Bit Depth** or set **Capture Rate** below your DAW's sample rate for digital texture. Raise **Tanh** for soft clipping or bring up **Comb Mix** to hear the Refiner's resonances.
3. Blend the full effect with **Dry/Wet**. Toggle your DAW's plugin bypass and use **Out** to match the processed level to the original by ear. Watch the output peak meter as you adjust.

Hover over a control name for a short description. Click an unlocked numeric readout to enter a value. The editor opens at up to 80% of its reference size and uses a smaller scale when space is limited. Drag the editor corner to resize it.

## Controls

- **Receiver.** **Bit Depth** sets amplitude resolution and **Capture Rate** sets how often the signal is sampled and held. **Crush** makes quantization coarser, **Shape** changes how the steps are spaced, and **Jitter** varies sample timing. **Mix** blends the whole section.
- **Waveshaper.** **Driver** pushes both nonlinear stages with fixed level compensation. **Tanh** adds soft clipping, **Fold** adds wavefolding, and **Threshold** sets where folding begins. Turn either drive to its minimum for **Off**. **Trim** adjusts the level before the section **Mix** and stays active with both drives Off.
- **Refiner.** **Comb Delay** sets the spacing of resonances and notches, **Feedforward** adds a delayed copy, and **Feedback** recirculates it. **Comb Damp** softens highs in the feedback path and **Comb Mix** blends the effect. **Dispersion Frequency** sets where phase shifts reshape transients and **Dispersion Mix** sets how much you hear. **Tone** tilts the balance between lows and highs. **High Pass** and **Low Pass** set their cutoffs, each with a **Filter Type** choice of Butterworth, Chebyshev I, or Chebyshev II.
- **Global.** **In** (Input Gain) sets the level before the dry and wet paths split. **Dry/Wet** (Global Mix) blends those paths. **Out** (Final Gain) adjusts the combined output.

The scopes show raw input and final output. The peak meters read in dBFS and latch overloads in red. Click a latched meter to clear it.

## Presets and randomization

Open the preset display to load a factory or user preset, save the current sound, or reset to defaults. An asterisk marks changes to the selected preset. User presets normally live in `%APPDATA%/DisDorktion/Presets`.

Click the dice to vary unlocked effect controls. The preset menu sets the **Randomization amount** and offers bulk lock and unlock actions. Right-click a Receiver, Waveshaper, or Refiner knob or its readout to lock or unlock it. Locks protect those controls from editor changes, dice rolls, and plugin preset loads or resets. The global controls stay editable and the dice leave their values in place.

## Project resources

- [Build from source or package the Windows installer](docs/BUILDING.md)
- [Interface, automation, and preset details](docs/PLUGIN_INTERFACE.md)
- [DSP contract](docs/DSP_CONTRACT.md) and [audition and offline rendering guide](docs/AUDITION_HARNESS.md)
- [Contributing](CONTRIBUTING.md), [AGPL-3.0-only license](LICENSE), and [third-party notices](THIRD_PARTY_NOTICES.md)
