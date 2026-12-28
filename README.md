# Volvo Sensus — Full-screen CarPlay (direct USB installer)

> **New, experimental:** [VY 0.3.0](VY-DIRECT.md) (Romanian): CarPlay and Android Auto in one VBF, without Homebrew.

[🇷🇴 Română](README_RO.md) · [Download the VBF installer](CarPlayF_v0.6.4-beta.vbf?raw=true)

An unofficial, experimental USB installation package for **CarPlay Full 0.6.4-beta** on compatible Volvo SPA Sensus infotainment systems. No Homebrew installation is required. This is a repack of the existing community application, not a new CarPlay implementation or Volvo firmware.

> [!WARNING]
> This package has passed offline integrity and unpacking checks, but this exact standalone VBF has not been validated in a real car. Unofficial software can cause infotainment failures, repeated restarts or permanent damage. There is no verified standalone uninstall or guaranteed recovery procedure. Install at your own risk; do not install if you cannot accept this risk.

## Compatibility

- Target: Volvo SPA with Sensus (pre-Google Android Automotive), IHU **3.2** and factory Apple CarPlay already enabled.
- Examples: compatible XC60, XC90, S60, V60, S90 and V90 models. Confirm the head unit and CarPlay software revision, not just the model year.
- The upstream beta also targets IHU 3.0 with reduced functionality, but this VBF is **not recommended for IHU 3.0/3.1**.
- Do not use on Google-based infotainment.
- Do not install alongside Lysview or other CarPlay Core-based apps. They may interfere with one another.

CarPlay Full requests a larger picture from the iPhone, up to 748 × 856 pixels instead of 748 × 480. The instrument-cluster map is experimental, may not support all navigation apps or software revisions, and should remain off during initial testing.

## Installation

1. Back up the contents of a USB stick. Format it as FAT32 with MBR partitioning. Formatting erases its data.
2. Download [CarPlayF_v0.6.4-beta.vbf](CarPlayF_v0.6.4-beta.vbf?raw=true) and copy only this file to the root of the stick.
3. On macOS, remove AppleDouble companion files before ejecting (replace VOLVO with your volume name):
   ```bash
   dot_clean -m /Volumes/VOLVO
   ```
4. With the car parked, follow the upstream [installation guidance](https://github.com/nis057489/Sensus_Fullscreen_Carplay#2-install-it-from-the-usb-stick): insert the stick, accept the Gracenote update prompt, and let installation finish without interruption.
5. Leave the USB connected, lock the car and allow the infotainment system to sleep for about five minutes. Unlock and check the app menu for CarPlay Full. Remove the USB once the app appears.
6. Start with the iPhone disconnected, open CarPlay Full, and connect your iPhone. Initially leave the experimental driver-display map disabled. Check cameras, audio, phone and normal Sensus controls while parked.

On Windows, use a FAT32/MBR USB drive (a 32 GB or smaller partition is recommended for easy formatting). On Mac, use Disk Utility and select Master Boot Record and MS-DOS (FAT). For larger USB drives, a FAT32 partition of 32 GB or less is recommended.

If the car reports a newer version is installed, stop rather than repeatedly attempting installation. The deployment part is 31667039 and the version letters are DG. The unit may have a newer version of this part already installed; hidden macOS files can also trigger a misleading error.

## Package details and verification

| Item | Value |
|---|---|
| Application | CarPlay Full 0.6.4-beta |
| Package ID | 0x000000DB |
| USB deployment part | 31667039 |
| USB version letters | DG |
| Size | 632,366 bytes |
| SHA-256 | `bbd0357a7e5e570052adacae5cebab7305bc1abfdfd80547725b22c03fcb24a4` |

Verify on macOS:
```bash
shasum -a 256 CarPlayF_v0.6.4-beta.vbf
```
On Windows PowerShell:
```powershell
Get-FileHash .\CarPlayF_v0.6.4-beta.vbf -Algorithm SHA256
```

All 16 original application files were preserved byte-for-byte, and the VBF was unpacked again to check its 19 destination files, CRCs, offsets and sizes. These checks do **not** establish vehicle compatibility, safety or absence of malicious behavior.

## Credits and source

CarPlay Full is developed by [nis057489](https://github.com/nis057489/Sensus_Fullscreen_Carplay), based on Lysview by Zephyre195 and other community work.

- [CarPlay Full — upstream source](https://github.com/nis057489/Sensus_Fullscreen_Carplay)
- [CarPlay Core — upstream source](https://github.com/nis057489/Sensus-CarPlay-Core)
- [Lysview](https://github.com/Lystic317/lysviewv2.0)
- [SPAppstore repository](https://github.com/aaayd/SPAppstore-Repo)
- [SPAppstore deployment tooling](https://github.com/aaayd/SPAppstore)
- [OpenIHU](https://www.openihu.com/)

This VBF was packaged from the original CarPlay Full 0.6.4-beta ZIP in the SPAppstore-Repo testing archive (repository snapshot `924e326bf547873b1c882d77c63cd1f21a97c955`, original ZIP SHA-256 `0e7efb7ca77ec395d37f6c1f6299b9820a2854cd6abf8fd6410297ff466f06a8`). The executable was not rebuilt or modified. The exact upstream source revision corresponding to that binary has not been independently established.

The application carries the [GPL-2.0 license](LICENSE-CarPlay-Full.txt) and original [copyright notices](NOTICE-CarPlay-Full.txt). The embedded third-party notices and licenses have been retained. See upstream projects for their respective source code and terms. This repository is independent and is not affiliated with or endorsed by Volvo or Apple.

## Testing and feedback

If you have tested this exact VBF, open an issue with your Volvo model/year, IHU version, original CarPlay behavior, installation result and any problems. Do not share your VIN or other personal information. No warranty or support guarantee is provided.
