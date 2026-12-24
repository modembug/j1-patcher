# Nikon 1 J1 Firmware Patcher

A native Windows application written in C++17 for patching the official
Nikon 1 J1 v1.40 firmware image into an experimental v1.45.00 build with:

- lens-status handling for dumb lens adapters
- focus magnification support
- M-mode exposure meter scale rendering

This is an unofficial community project and is not affiliated with Nikon.

## Screenshots

### Windows GUI

![Nikon 1 J1 Firmware Patcher GUI](docs/patcher-gui.png)

### Command line

![Nikon 1 J1 Firmware Patcher CLI](docs/patcher-cli.png)

## Requirements

- Windows 10 or later (64-bit)
- Official Nikon 1 J1 v1.40 firmware `J1_0140.bin`
  - Size: `13,720,928` bytes
  - SHA-256: `ec9720657ae05313fea5adc887cd7f2de4376ee1e7813f8d239eb3dbf357d009`

The input is verified by both size and SHA-256. Any other firmware file is
rejected before patching.

## Usage

### GUI

1. Run `j1_patcher.exe`.
2. Select the official `J1_0140.bin` as the input firmware.
3. Choose an output filename.
4. Optionally select a reference v1.45.00 firmware file for a byte-for-byte
   comparison.
5. Click **Patch Firmware**.

The log pane displays all verification and patching results.

### Command line

```powershell
j1_patcher_cli.exe J1_0140.bin J1_patched.BIN
j1_patcher_cli.exe J1_0140.bin J1_patched.BIN --reference J1_0145.BIN
```

Exit code is `0` on success and non-zero on failure.

## What the patcher checks

- Input size and SHA-256 match the exact official J1 v1.40 image.
- The Nikon 1 container decrypts and validates structurally.
- Module and package CRC-16 values are valid.
- Unpacked AX and BX module SHA-256 hashes match the base modules.
- Every patch location contains the expected original bytes before changing.
- All 7 embedded version strings are updated from `Ver.1.4004` to `Ver.1.4500`.
- Module directory names are updated to `ax75014500.bin` and `bx75014500.bin`.
- Module and package CRCs are recomputed after patching.
- Output size and SHA-256 are verified against the expected v1.45.00 image
  before the output file is written.
- When `--reference` or the reference field is used, the output must be
  byte-identical to the selected reference.

## Building

Requires MinGW-w64 with `g++` and `windres` available on `PATH`:

```bat
build.bat
```

This produces `j1_patcher.exe` (Win32 GUI) and `j1_patcher_cli.exe` (console).
The executables are statically linked for the C++ runtime and depend only on
standard Windows system/UCRT DLLs.

## Files

- `j1_core.hpp`, `j1_core.cpp` — SHA-256, Nikon 1 container handling, CRC-16,
  patch application, and output verification.
- `main_gui.cpp` — Win32 GUI front end.
- `main_cli.cpp` — command-line front end.
- `n1_tables.hpp` — Nikon 1 3-table XOR data.
- `app.manifest`, `app.rc` — Windows manifest and resource script.
- `build.bat` — build script.

## Credits

`n1_tables.hpp` uses Nikon 1 XOR tables derived from
[open-camera-firmware](https://github.com/iampaulc/open-camera-firmware)
(MIT License). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Warning

This is experimental modified firmware. Flashing modified firmware can brick
your camera. Use this tool and any resulting firmware at your own risk.
