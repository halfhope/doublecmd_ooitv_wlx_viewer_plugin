# Double Commander OOITV Lister Plugin
[![License: GPLv3](https://img.shields.io/badge/License-GPL%20v3-green?style=plastic)](LICENSE)

A plugin for [Double Commander](https://github.com/doublecmd/doublecmd) for quick file preview (Ctrl+Q) based on Oracle Outside In Technology Viewer 8.5.3.  
**Note:** The plugin uses proprietary software (Oracle Outside In Technology Viewer), which is distributed separately to avoid license violations. See details in the [Caveats](#caveats) section.

## Other Languages
- [Русский](README_RU.md)

## Changelog
- [CHANGELOG.md](docs/CHANGELOG.md)

## Screenshots
- [SCREENSHOTS.md](docs/SCREENSHOTS.md)

## Features
- Supports previewing over 600 file types. Full list available in [Oracle documentation](https://docs.oracle.com/outsidein/853/oit/supportdocs/ds_oitfiles_8_5_3.pdf).
- Text search within the opened document.

## Caveats
- **32-bit Architecture:** Oracle Outside In Technology Viewer is compiled for 32-bit systems. Ensure your system supports running 32-bit applications, even if Double Commander is 64-bit.
- **X11 Reparenting:** To ensure compatibility between 32-bit and 64-bit applications, the plugin uses a separate 32-bit application (`viewer`) embedded into Double Commander via X11 reparenting.
- **UNIX Socket:** Communication between the plugin and viewer is handled through the `/tmp/viewer_socket` socket.
- **Outdated Version:** Version 8.5.3 is the last one supporting Linux. Oracle discontinued support for the Viewer technology on Linux in newer versions (current version is 8.5.7).
- **Motif Interface:** Uses an outdated Motif-based interface. Replacement is not feasible due to limitations of Oracle's proprietary libraries.
- **Copy Limitation:** Copying text from the preview window does not work. The reason is unknown; tracing X11 calls may be required.

## Compatibility
- Qt 6
- Wayland (with XWayland)

## Dependencies
### For Viewer
32-bit libraries:
- `libXm.so.3` (version 3.0.2 or newer recommended due to issues in OpenMotif 2.2.2)
- `libstdc++.so.5.0.5`
- `libgcc.so.1`
- `libXt.so.6`

### For Plugin
- Qt 6

For testing, the `viewer` application can be run independently.

## Installation
1. Install the dependencies listed above.
2. Download Oracle Outside In Technology Viewer 8.5.3 (32-bit Linux version) from the [Oracle portal](https://edelivery.oracle.com/osdc/faces/SoftwareDelivery) and extract it to a convenient directory.
3. Update the `Makefile` with paths to Oracle's header files and libraries.
4. Build the plugin using `make`.

## License
- [GPL v3.0](LICENSE.md)