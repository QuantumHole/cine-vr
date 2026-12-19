<!--
SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>

SPDX-License-Identifier: GPL-3.0-or-later
-->

# Contributing

Contributions are welcome. Bug reports, test additions, documentation improvements and source code changes should be submitted through the project's issue tracker or pull request workflow.

## Development setup

1. Read `INSTALLATION.md` and install the build and test dependencies.
2. Create a topic branch from `main`.
3. Make small, reviewable changes.
4. Run formatting, tests and license checks before opening a pull request.

## Build and test commands

```sh
make gnu
make llvm
make clean
make check
make lint
make doc
make analyze
```

`make check` runs the SVG style test and the SVG mesh render test. In a headless environment, use:

```sh
xvfb-run -a make check
```

The CI workflow validates both a test build and compilation with GCC and Clang.

## Source style

- The project uses C++14 and warnings are treated as errors.
- Format C and C++ sources with the repository configuration:

  ```sh
  make format
  ```

- Keep headers and implementations paired.
- Prefer focused functions and descriptive names.
- Preserve existing naming, include and namespace conventions.
- Do not silently weaken compiler warnings or sanitizers.

The formatter processes all C, C++ and header files below the repository root. Review the resulting diff before committing.

## Licensing and copyright

The project uses SPDX metadata and checks licensing with REUSE.

Every new source or documentation file needs an SPDX copyright and license header. Use:

```text
SPDX-FileCopyrightText: 2026 Your Name <you@example.com>
SPDX-License-Identifier: GPL-3.0-or-later
```

For binary or graphical assets, use the license required for that asset type. Existing SVG images use `CC-BY-SA-3.0-DE`.

Run:

```sh
reuse lint
```

or:

```sh
make lint
```

Do not remove SPDX headers or license information from existing files.

## Pull requests

A pull request should include:

- A clear description of the problem and solution.
- Relevant build or test commands and their results.
- Screenshots or recordings for visible UI changes.
- An explanation of API, configuration or behavior changes.
- Tests or a reason why tests cannot be added.

Keep unrelated changes out of the same pull request.

## Reporting bugs

Please include:

- The Linux distribution and desktop session.
- GCC or Clang version.
- Graphics driver and OpenGL renderer information.
- OpenVR/SteamVR runtime version.
- Headset model.
- Exact build, launch or runtime command.
- Relevant terminal output and reproduction steps.
