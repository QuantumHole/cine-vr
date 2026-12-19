<!--
SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>

SPDX-License-Identifier: GPL-3.0-or-later
-->

# Installation

Cine-VR is a native C++ application for Linux. It uses OpenGL, GLFW, OpenVR and several multimedia libraries.

## Hardware and runtime requirements

- A Linux desktop session.
- A compatible OpenVR headset and a working SteamVR/OpenVR runtime.
- OpenGL support and graphics drivers for the desktop and VR compositor.
- A media installation supported by `libmpv`.

Cine-VR supports native Wayland, X11 and XWayland sessions. Native Wayland support is not sufficient on its own: the installed OpenVR compositor must also support running in the selected session.

## Build dependencies

The build requires:

- GCC or Clang with C++14 support.
- GNU Make.
- `pkg-config`.
- `scan-build` from Clang tools for `make all`, `make gnu` and `make llvm`.
- The development packages for:
  - GLFW 3.4 or newer
  - OpenVR
  - GLM
  - OpenGL
  - libpng
  - libjpeg
  - FreeType 2
  - libmpv
  - FFmpeg (`libavformat`, `libavcodec`, `libavutil`, `libswscale`)
  - SQLite 3
  - OpenSSL libcrypto
  - fontconfig
  - libxml2

For Ubuntu or Debian-based systems, the dependencies used by the project workflow can be installed with:

```sh
sudo apt-get update
sudo apt-get install gcc g++ clang clang-tools make pkg-config \
  imagemagick librsvg2-bin libglfw3-dev libopenvr-dev libglm-dev \
  libmpv-dev libpng-dev libjpeg-dev libfreetype-dev libavformat-dev \
  libavcodec-dev libavutil-dev libswscale-dev libsqlite3-dev \
  libssl-dev libfontconfig-dev libxml2-dev xvfb
```

Package names differ between distributions. Verify that GLFW was built with the Wayland backend if native Wayland support is required.

## Build

From the repository root:

```sh
make gnu
```

This builds with GCC. To build with Clang:

```sh
make llvm
```

To build using the currently configured compiler:

```sh
make all
```

The executable is written to `./cine-vr`. Clean generated objects and the executable with:

```sh
make clean
```

To compile with both supported toolchains without retaining their build output:

```sh
make compile-headless
```

## Run

Usually, the VR runtime is started automatically by just running:

```sh
./cine-vr
```

Cine-VR tries to detect the desktop backend (X11/Wayland) automatically by default. If needed, select the desktop backend explicitly with:

```sh
CINE_VR_PLATFORM=wayland ./cine-vr
CINE_VR_PLATFORM=x11 ./cine-vr
CINE_VR_PLATFORM=auto ./cine-vr
```

- `wayland` selects the native Wayland backend.
- `x11` selects X11 or XWayland.
- `auto` lets GLFW choose an available platform.

If a native session starts a companion window but no VR output appears, verify the SteamVR/OpenVR compositor and graphics device configuration independently of Cine-VR.

## Optional test dependencies

The test suite additionally requires:

- `librsvg`'s `rsvg-convert` command.
- `xvfb` for headless OpenGL testing.

Run tests in a virtual display:

```sh
xvfb-run -a make check
```
