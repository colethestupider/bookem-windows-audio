# Jasper Lake Windows Audio Drivers (Drawcia / Drawman)

Open-source Windows 10/11 (x64) audio drivers ported from `jinlon-windows-audio` for **Jasper Lake (Dedede)** Chromebooks.

Tested and working on **Drawcia / Drawman** (Intel Celeron N4500).

## Supported Hardware
- **Audio DSP:** Intel Jasper Lake SOF (`PCI\VEN_8086&DEV_4DC8`)
- **Codec:** Realtek RT5682I-VS (`ACPI\RTL5682`)
- **Speaker Amp:** MAX98360A (GPIO)

### What Works
- Internal speakers
- Volume control & mute

*(Headphone jack and internal mic have not been fully tested yet—feel free to open an issue if you test them.)*

## Requirements
- Windows 10 or 11 (64-bit)
- **Secure Boot disabled** in UEFI (required for Windows Test-Signing mode)

## Installation
1. Grab the latest `jsl-audio-drivers.zip` from the **[Releases](../../releases)** page.
2. **Extract the entire ZIP** to a normal folder (don't run it from inside the ZIP preview).
3. Right-click **`install.cmd`** and select **Run as administrator**.
4. Reboot when prompted so Test-Signing mode activates and the drivers load.

## Building from Source
You don't need Visual Studio or the WDK installed locally—this repo includes a GitHub Actions workflow (`.github/workflows/build.yml`) that downloads the WDK, compiles all four drivers (`sklhdaudbus`, `max98357a`, `rt5682s`, `jinlonaudio`), and test-signs them automatically. Just fork the repo and run the workflow under the **Actions** tab.

## Credits & Licenses
- Upstream base: `jinlon-windows-audio`
- Codec driver: `coolstar/rt5682s`
- SOF firmware & topology (`sof-jsl.ri` & `sof-jsl-rt5682-mx98360a.tplg`): Intel SOF Project (`sof-bin` v2.2.6)

See `LICENSE`, `THIRD_PARTY_LICENSES.md`, and `src/jinlonsof/firmware/LICENCE.Intel` for full license details.
