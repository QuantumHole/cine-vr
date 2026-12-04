#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
#
# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import json
import re
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

import numpy as np
from PIL import Image


def svg_view_box(svg_path):
    root = ET.parse(svg_path).getroot()
    view_box = root.get("viewBox")
    if view_box:
        values = [float(value) for value in re.split(r"[\s,]+", view_box.strip())]
        if len(values) == 4 and values[3] != 0:
            return abs(values[2] / values[3])
    return None


def svg_aspect_ratio(svg_path):
    root = ET.parse(svg_path).getroot()
    def numeric_dimension(name):
        match = re.match(r"\s*([0-9]*\.?[0-9]+)", root.get(name, ""))
        return float(match.group(1)) if match else None

    width = numeric_dimension("width")
    height = numeric_dimension("height")
    if width and height:
        return width / height
    raise ValueError(f"Cannot determine SVG aspect ratio: {svg_path}")


def main():
    parser = argparse.ArgumentParser(
        description=(
            "Render an SVG with librsvg and the project's GraphicsSVG OpenGL mesh renderer, "
            "then write both images and a visual difference image."
        ),
        epilog=(
            "Examples:\n"
            "  source/test/compare_svg_render.py tiger.svg\n"
            "  source/test/compare_svg_render.py images/logo-cinevr.svg --size 1200\n"
            "  source/test/compare_svg_render.py tiger.svg --output /tmp/tiger-check\n\n"
            "Build the renderer first with: make svg-mesh-render\n"
            "Requires rsvg-convert, Pillow, and NumPy."
        ),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("svg", type=Path, help="SVG input file to compare")
    parser.add_argument(
        "--size", type=int, default=900, metavar="PIXELS",
        help="width and height of the square comparison images (default: 900)",
    )
    parser.add_argument(
        "--mesh-renderer", type=Path, default=Path("build/svg_mesh_render"), metavar="PATH",
        help="path to the offscreen OpenGL mesh renderer (default: build/svg_mesh_render)",
    )
    parser.add_argument(
        "--output", type=Path, default=Path("build/svg-compare"), metavar="DIR",
        help="directory for reference.png, mesh.png, and difference.png (default: build/svg-compare)",
    )
    parser.add_argument(
        "--metrics-json", type=Path, metavar="PATH",
        help="also write pixel error metrics as JSON to PATH",
    )
    arguments = parser.parse_args()

    if arguments.size <= 0:
        parser.error("--size must be a positive integer")
    if not arguments.svg.is_file():
        parser.error(f"SVG input does not exist or is not a file: {arguments.svg}")
    if not arguments.mesh_renderer.is_file():
        parser.error(
            f"mesh renderer not found: {arguments.mesh_renderer}; build it with 'make svg-mesh-render'"
        )
    if not shutil.which("rsvg-convert"):
        parser.error("rsvg-convert was not found on PATH; install librsvg")

    arguments.output.mkdir(parents=True, exist_ok=True)
    reference = arguments.output / "reference.png"
    rendered = arguments.output / "mesh.png"
    difference = arguments.output / "difference.png"

    view_box_aspect = svg_view_box(arguments.svg)
    aspect = view_box_aspect if view_box_aspect is not None else svg_aspect_ratio(arguments.svg)
    if aspect >= 1.0:
        raster_width = arguments.size
        raster_height = max(1, round(arguments.size / aspect))
        render_option = ["-w", str(raster_width)]
    else:
        raster_width = max(1, round(arguments.size * aspect))
        raster_height = arguments.size
        render_option = ["-h", str(raster_height)]

    with tempfile.NamedTemporaryFile(suffix=".png", dir=arguments.output, delete=False) as temporary:
        temporary_reference = Path(temporary.name)
    try:
        render_options = render_option if view_box_aspect is not None else ["-w", str(arguments.size * 2)]
        subprocess.run([
            "rsvg-convert", *render_options, str(arguments.svg), "-o", str(temporary_reference),
        ], check=True)
        raster = Image.open(temporary_reference).convert("RGBA")
        if view_box_aspect is None:
            content_bounds = raster.getchannel("A").getbbox()
            if content_bounds is None:
                raise ValueError(f"SVG has no rendered pixels: {arguments.svg}")
            raster = raster.crop(content_bounds)
            scale = arguments.size / max(raster.size)
            raster = raster.resize((max(1, round(raster.width * scale)), max(1, round(raster.height * scale))), Image.Resampling.LANCZOS)
            reference_image = Image.new("RGB", (arguments.size, arguments.size), (0, 0, 0))
            reference_image.paste(raster, ((arguments.size - raster.width) // 2, (arguments.size - raster.height) // 2), raster)
        else:
            raster = raster.convert("RGB")
            reference_image = Image.new("RGB", (arguments.size, arguments.size), (0, 0, 0))
            reference_image.paste(raster, ((arguments.size - raster.width) // 2, (arguments.size - raster.height) // 2))
        reference_image.save(reference)
    finally:
        temporary_reference.unlink(missing_ok=True)
    subprocess.run([
        str(arguments.mesh_renderer), str(arguments.svg), str(rendered), str(arguments.size),
    ], check=True)

    expected = np.asarray(Image.open(reference).convert("RGB"), dtype=np.int16)
    actual = np.asarray(Image.open(rendered).convert("RGB"), dtype=np.int16)
    delta = np.abs(expected - actual)
    Image.fromarray(np.uint8(np.clip(delta * 3, 0, 255))).save(difference)

    changed = np.max(delta, axis=2) > 12
    metrics = {
        "changed_pixels": int(np.count_nonzero(changed)),
        "changed_ratio": float(np.count_nonzero(changed) / changed.size),
        "mean_absolute_rgb": float(delta.mean()),
        "p95_absolute_rgb": float(np.percentile(delta, 95)),
    }
    if arguments.metrics_json:
        arguments.metrics_json.parent.mkdir(parents=True, exist_ok=True)
        arguments.metrics_json.write_text(json.dumps(metrics, indent=2) + "\n", encoding="utf-8")

    print(f"Reference: {reference}")
    print(f"Mesh:      {rendered}")
    print(f"Diff x3:   {difference}")
    print(f"Changed pixels (>12): {metrics['changed_pixels']}")
    print(f"Mean absolute RGB error: {metrics['mean_absolute_rgb']:.4f}")
    print(f"95th-percentile absolute RGB error: {metrics['p95_absolute_rgb']:.0f}")


if __name__ == "__main__":
    main()