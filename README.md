# aPathetic FX

A Windows VST3 + standalone multi-effects processor with the same 1980s home electronic organ aesthetic as **aPathetic Synth**.

**Manufacturer:** aPathetic2  
**Version:** 1.0.0  
**Formats:** VST3 (64-bit), Standalone  

## Download (installer)

**[Download aPathetic FX for Windows (setup)](https://github.com/aPathetic2/aPathetic-FX/releases/latest)**

Or open the [Releases](https://github.com/aPathetic2/aPathetic-FX/releases) page and get the latest setup `.exe`.

### Install

1. Run the setup executable (admin rights required).  
2. **Standalone** → `C:\Program Files\aPathetic FX\`  
3. **VST3** → `C:\Program Files\Common Files\VST3\aPathetic FX.vst3`  
4. Rescan plugins in your DAW if needed.  

Presets are stored per-user in:

`%APPDATA%\aPathetic FX\Presets\`

## Features

Signal chain (in order):

1. **Input gain**  
2. **Drive** (soft-clip waveshaper)  
3. **Tone filter** (low / high / band-pass)  
4. **Tone EQ** (bass / mid / treble + mid frequency, ±12 dB)  
5. **Phaser** (4–12 stage allpass)  
6. **Chorus**  
7. **Rotary / Leslie** (horn + drum, speed ramp, Doppler / AM / pan)  
8. **Echo / delay** (free time or host-tempo sync)  
9. **Hall / reverb**  
10. **Compressor / limiter** (stereo-linked peak, soft knee, parallel mix, GR meter)  
11. **Output gain**  

**Dual modulation LFOs:**

- Two independent LFOs with full controls  
- Waveforms: sine, saw, square, triangle, sample & hold  
- Free rate or tempo sync, phase offset, bipolar / unipolar  
- Destinations across the FX chain (filter, EQ, phaser, rotary, delay, reverb, comp, output, …)  
- Amber pilot lamps show live LFO levels  

Also includes:

- Hard **bypass** (not randomised by RANDOM)  
- **In / out** peak meters  
- Preset save / load / init / random  
- Organ-style UI (wood, ivory, gold, amber)  
- Compact ~Harmor-class editor (**1080×640**)  

## Requirements

- Windows 10/11 **64-bit**  
- A VST3 host (FL Studio, Ableton, Reaper, etc.) for the plugin format  
- [JUCE](https://juce.com/) (to build from source)  
- Visual Studio 2022 or 2026 with C++ desktop workload  

## Build from source

1. Install JUCE and open `aPathetic FX.jucer` in **Projucer**.  
2. Set the global JUCE modules path if needed, then **save** to export Visual Studio projects.  
3. Open `Builds/VisualStudio2026/aPathetic FX.sln` (or VS2022).  
4. Build **Release | x64** for Shared Code, Standalone Plugin, and VST3.  

Icon assets live in `Assets/` (`icon.png` / `icon.ico`).  

### Optional: Windows installer

1. Install [Inno Setup 6](https://jrsoftware.org/isinfo.php).  
2. Build Release standalone + VST3.  
3. From PowerShell:

```powershell
cd Installer
.\build-installer.ps1
```

Output: `Installer/Output/aPatheticFX-Setup-<version>.exe`

## Project layout

```
Source/              Plugin + FX engine + UI
JuceLibraryCode/     Projucer-generated includes
Assets/              App icon
Installer/           Inno Setup script + icon assets
Builds/              Visual Studio projects (build outputs gitignored)
```

## Companion plugin

This is the effects sibling of **[aPathetic Synth](https://github.com/aPathetic2/aPathetic-Synth)**. Same manufacturer codes (`Darr` / aPathetic2), look-and-feel, and project conventions — different plugin code (`aPFx`) so hosts treat them as separate products.

## License

Copyright aPathetic2. All rights reserved unless otherwise stated.
