# VY — for Volvo Sensus

[Română](VY-README_RO.md) · [VY UI preview installer](VY_v0.1.0-ui-preview.vbf?raw=true) · [Source archive](VY_v0.1.0-source.zip?raw=true)

![VY selection UI, rendered on a desktop with Qt 6](VY-preview.png)

## Status: 0.1.0 UI preview — no phone projection

VY is a noncommercial experimental project aiming to offer one application icon for Apple CarPlay and Android Auto on compatible Sensus head units. This preview implements the selector and persistence only. The buttons **do not launch CarPlay or Android Auto yet**. No phone detection is included. No projection engine is installed, modified or started by VY.

- One VY icon with a subtle Swedish flag.
- Two manual selections, with the last choice persisted in VY's own data folder.
- Separate provisional Package ID: `0x000000E0`. It differs from CarPlay Full (`0x000000DB`) and Android Auto+ (`0x000000DA`).
- Verify that E0 is not already occupied on your particular unit before installation. There is no authoritative inventory of every Volvo app ID.
- No standalone uninstall/recovery procedure has been validated.

> [!WARNING]
> This is a new native Windows CE application, tested offline only. A successful build, desktop UI test or archive checksum does not mean safe operation in a vehicle. Unofficial software may cause infotainment failure. Do not install if you cannot accept this risk. Test only while the vehicle is parked. Do not use on Google-based systems or on an unverified IHU.

## Controlled test (IHU 3.2 Sensus only)

1. Back up the USB stick and prepare FAT32/MBR. Copy only `VY_v0.1.0-ui-preview.vbf` into its root (not the older CarPlay Full installer at the same time).
2. On macOS remove AppleDouble companion files before ejecting: `dot_clean -m /Volumes/VOLVO` (replace VOLVO with your USB volume name).
3. With the car parked, follow the original [USB deployment guidance](https://github.com/aaayd/SPAppstore#install). Accept the Gracenote update only if you intend to install this experimental application.
4. After the update finishes, lock the car with the stick still attached and wait about five minutes. Unlock and locate VY in the Sensus app list. Remove the stick after VY appears.
5. Open VY, select Apple CarPlay or Android Auto, and check that the UI reports the preference saved. Close and reopen VY; the selected option should be marked. Repeat after a full head-unit sleep.
6. Verify that CarPlay Full, cameras, audio and normal Sensus controls still operate independently. Stop if anything is abnormal. Do not start VY while driving.

If the unit rejects the VBF (e.g. a newer version is installed), stop and report the message. Do not force a downgrade or blindly increase version letters.

| Field | Value |
|---|---|
| Version | 0.1.0-ui-preview |
| App Package ID | 0x000000E0 (provisional) |
| USB part / revision | 31667039 / DH |
| Size | 59,002 bytes |
| SHA-256 | `7b75009022c8cd049abe7ea1bdd1d4d8eb0dd109da6da01f4b9fba923b810aa4` |

This deployment writes only the E0 app/data paths and its E0 icon entries. It does not write DA or DB. The USB version letters share the Gracenote deployment part with other community apps; future USB updates may require a higher accepted revision.

## Verification performed

- Cross-compiled ARM Windows CE executable with the OpenIHU-derived toolchain. PE relocation, imports and instruction checks passed.
- Unpacked the VBF again and compared every app file; 13 destinations and all checksums/offsets verified.
- Native preference logic tested with simulated file I/O: missing/corrupt state, both choices, write failure, flush failure and reread.
- Qt 6 desktop smoke test: both buttons emit correct signals; hidden interface does not process selection. The picture above is the desktop simulation, **not** a photo of a car.
- No test on actual Sensus Qt 5.1 or IHU hardware has been performed.

## Build and next steps

The source archive contains the QML page, Windows CE native shell, persistence implementation, VBF packer, icon source, test programs and retained licenses. Extract the archive, then from its folder:

```bash
python -m pip install ziglang pillow
python tools/make-icons.py
python build.py DH
```

Build output: `build/car/VY_v0.1.0-ui-preview.vbf`. The current toolchain used ziglang 0.17.1. For the host choice test on a system with g++:

```bash
g++ -std=c++17 -DVY_HOST_TEST view/choice.cpp tests/test_choice.cpp -o test-choice
./test-choice
```

For the desktop QML smoke test after building:

```bash
python -m pip install PySide6-Essentials
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software python tests/test_qml.py
```

Next: obtain and verify matching CarPlay Core sources, design a QtArbiter-aware engine switch that releases shared resources and prevents concurrent sessions, then validate each engine in a parked vehicle. Running an existing view executable directly is not treated as a supported integration. No auto-start or device detection is planned for this stage.

## Credits and terms

VY's UI, badge and choice handling are new. Native shell and packaging/build infrastructure are adapted from [Fuel/SPAppstore](https://github.com/aaayd/SPAppstore) by aaayd, under PolyForm Noncommercial 1.0.0, with [OpenIHU](https://github.com/x119/OpenIHU) MIT SDK and HMI research from [sensus-sdk](https://github.com/sls13n/sensus-sdk). The source archive includes the relevant licenses and notices. This project is not affiliated with Volvo, Apple or Google. The original CarPlay Full installer in this repository is separate and unchanged.
