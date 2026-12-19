<!--
SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>

SPDX-License-Identifier: GPL-3.0-or-later
-->

# Architecture

Cine-VR is a native C++ application that combines OpenVR input, OpenGL rendering and `libmpv` media playback.

## Main components

```mermaid
flowchart LR
    Main[main] --> App[Application]
    App --> VR[OpenVRInterface]
    App --> Render[RenderManager]
    App --> Player[Player]
    App --> UI[Menu and GUI controls]
    Render --> GL[OpenGL resources]
    Player --> MPV[libmpv]
    App --> DB[SQLite thumbnail store]
    UI --> SVG[SVG resources]
```

### Application

`Application` starts the VR and GLFW/OpenGL subsystems, owns the principal application state and drives the frame loop. It coordinates controller input, the menu, player state and both view targets.

### VR and input

`OpenVRInterface` wraps the OpenVR runtime. Controller state is mapped to UI and media actions through the classes in `source/gui/controller.*` and `source/application.*`.

OpenVR action bindings are loaded from `actions/`. The bindings support generic VR controllers and Vive configurations.

### Rendering

The classes in `source/opengl/` form a small abstraction over OpenGL objects:

- `GLContext`, `VAO` and `VBO` manage context and vertex data.
- `Texture`, `Framebuffer` and render targets manage image output.
- `ShaderSet` selects and supplies shader programs.
- `Shape`, `ShapeSet` and `RenderManager` assemble and submit scene geometry.

The HMD is rendered stereoscopically through OpenVR. The companion window uses the same scene and UI state but a separate desktop target.

### GUI

The GUI is implemented in the source tree instead of relying on a third-party widget toolkit. `Panel`, `LinePanel` and `ScrollPanel` provide layout primitives. Buttons, gauges and list elements provide interaction. SVG resources are parsed and converted into renderable shapes.

The menu is described in source code and connected to media and application commands through `MenuCommandHandler`.

### Media playback

`Player` integrates `libmpv` for video decoding and playback, including audio and subtitle track selection. The application also uses FFmpeg libraries to generate thumbnails.

### Thumbnail storage

`ThumbnailGenerator` creates preview images. `ThumbnailStore` stores thumbnail data and related metadata in SQLite. Rendered thumbnails are combined into texture data for efficient OpenGL access.

### Resources

SVG graphics and GLSL shaders are embedded into the executable during the build. `ResourceManager` resolves embedded resource names and returns their binary contents at runtime.

## Frame flow

1. Process window, controller and application events.
2. Update menu and media state.
3. Update player and thumbnail state when needed.
4. Submit or update OpenGL scene resources.
5. Render one frame for each eye.
6. Submit the eye textures to OpenVR.
7. Render the companion desktop window.

## Build-time flow

1. Make resolves C++ object dependencies and compiler settings.
2. Source files compile with C++14.
3. `objcopy` embeds resource files from `images/` and `shaders/`.
4. Generated resource tables register embedded names and symbols.
5. Linkage combines application, library and resource objects into `cine-vr`.
