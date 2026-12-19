<!--
SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>

SPDX-License-Identifier: GPL-3.0-or-later
-->

# Development Guide

This document describes the build layout and the main parts of the implementation.

## Directory overview

- `source/main.cpp`: application entry point.
- `source/application.*`: application lifecycle and top-level coordination.
- `source/controller.*`: OpenVR controller handling.
- `source/database/`: SQLite storage and thumbnail indexing.
- `source/gui/`: menus, panels, buttons, gauges and text/graphics rendering support.
- `source/opengl/`: OpenGL resources, shaders, render targets and render management.
- `source/player/`: `libmpv` media playback integration.
- `source/util/`: filesystem, XML/CSS, strings, resources and OpenVR helpers.
- `source/test/`: regression and rendering tests.
- `images/` and `shaders/`: application resources embedded into the executable.
- `actions/`: OpenVR action bindings and controller configuration.
- `common/`: shared Makefile, formatting and license configuration.

## Build system

The root `Makefile` declares the executable objects and application dependencies. Shared compiler, linker and warning settings are in `common/cplusplus.mk`.

The build uses C++14 and enables AddressSanitizer and UndefinedBehaviorSanitizer by default. Static analysis is run through `scan-build` for normal build targets.

Embedded resources are found from `images/` and `shaders/` and converted into object files with `objcopy`. Resource lookup is generated in `build/resources.inc` and `build/resources_map.inc`.

Useful targets:

- `make all`: build with the configured compiler and static analysis.
- `make gnu`: build with GCC and Clang static analysis.
- `make llvm`: build with Clang and Clang static analysis.
- `make check`: build and run tests.
- `make clean`: remove build products and analysis output.
- `make lint`: format, annotate licenses and lint SPDX metadata.
- `make doc`: generate and open Doxygen documentation.
- `make analyze`: run cppcheck.
- `make compile`: clean and build both compiler variants.
- `make compile-headless`: build both compiler variants without interactive output.

## Runtime architecture

The application separates concerns into several subsystems:

1. `Application` owns startup and coordinates the main loop.
2. `OpenVRInterface` communicates with the VR runtime and controllers.
3. `RenderManager` and OpenGL classes manage frames, targets, textures and rendering objects.
4. `Menu`, `Panel` and GUI controls implement the desktop and VR interface.
5. `Player` delegates media decoding and playback to `libmpv`.
6. `ThumbnailStore` and `ThumbnailGenerator` cache thumbnails in SQLite and prepare texture data.
7. `ResourceManager` loads embedded SVG and shader resources.

The companion window and HMD views are different render targets for the same application scene and interface state.

## Documentation

Doxygen configuration is in `common/Doxyfile`. Generate the API documentation with:

```sh
make doc
```

Public classes and functions should be documented when their purpose, lifetime or ownership semantics are not obvious from the name. Cross-link related types and mention important invariants near the implementation.

## Testing

Tests are defined in `Makefile` and source files under `source/test/`:

- `svg_style_test` validates SVG style parsing and conversion.
- `svg_mesh_render` renders SVG scenes through a hidden OpenGL context for image-comparison testing.

Run the tests on Xvfb in headless CI or development environments:

```sh
xvfb-run -a make check
```

For an OpenGL test failure, preserve the generated reference/current images and inspect the OpenGL driver, GLFW platform and Xvfb setup before changing rendering logic.

## Debugging

Keep AddressSanitizer and UndefinedBehaviorSanitizer enabled during normal development. If a crash only appears in one toolchain, reproduce it independently with `make gnu` and `make llvm`.

For VR problems, verify the OpenVR/SteamVR runtime separately and inspect the selected `CINE_VR_PLATFORM` backend. The application logs runtime and rendering errors to the process console.
