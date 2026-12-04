#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
#
# SPDX-License-Identifier: GPL-3.0-or-later

import json
import math
import os
import subprocess
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
BASELINE_PATH = Path(__file__).with_name("svg_render_baseline.json")
COMPARE_SCRIPT = Path(__file__).with_name("compare_svg_render.py")
MESH_RENDERER = ROOT / "build/svg_mesh_render"


def repository_svg_files():
    candidates = set(ROOT.glob("*.svg"))
    candidates.update((ROOT / "images").glob("*.svg"))
    return sorted(path for path in candidates if path.is_file())


class SVGRenderRegressionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.baseline = json.loads(BASELINE_PATH.read_text(encoding="utf-8"))
        if not MESH_RENDERER.is_file():
            raise AssertionError("Mesh renderer is missing; run 'make svg-mesh-render' first")

    def test_all_repository_graphics_stay_within_baseline(self):
        svg_files = repository_svg_files()
        self.assertTrue(svg_files, "No SVG files found in the repository root or images/")

        baseline_metrics = self.baseline["metrics"]
        unbaselined = [path.relative_to(ROOT).as_posix() for path in svg_files
                       if path.relative_to(ROOT).as_posix() not in baseline_metrics]
        self.assertFalse(
            unbaselined,
            "SVG files have no render baseline; review and add them to source/test/svg_render_baseline.json: "
            + ", ".join(unbaselined),
        )

        size = self.baseline["size"]
        pixel_count = size * size
        changed_tolerance = math.ceil(self.baseline["changed_ratio_tolerance"] * pixel_count)
        mean_tolerance = self.baseline["mean_absolute_rgb_tolerance"]
        p95_tolerance = self.baseline["p95_absolute_rgb_tolerance"]
        failures = []

        with tempfile.TemporaryDirectory(prefix="svg-render-regression-") as temporary:
            temporary_path = Path(temporary)
            environment = os.environ.copy()
            environment["ASAN_OPTIONS"] = "detect_leaks=0"

            for svg_path in svg_files:
                relative_path = svg_path.relative_to(ROOT).as_posix()
                expected = baseline_metrics[relative_path]
                safe_name = relative_path.replace("/", "__")
                output_directory = temporary_path / safe_name
                metrics_path = temporary_path / f"{safe_name}.json"
                command = [
                    str(COMPARE_SCRIPT),
                    str(svg_path),
                    "--size", str(size),
                    "--mesh-renderer", str(MESH_RENDERER),
                    "--output", str(output_directory),
                    "--metrics-json", str(metrics_path),
                ]
                result = subprocess.run(command, cwd=ROOT, env=environment,
                                        capture_output=True, text=True)
                if result.returncode != 0:
                    failures.append(f"{relative_path}: renderer failed\n{result.stdout}{result.stderr}")
                    continue

                actual = json.loads(metrics_path.read_text(encoding="utf-8"))
                changed_limit = expected["changed_pixels"] + changed_tolerance
                mean_limit = expected["mean_absolute_rgb"] + mean_tolerance
                p95_limit = expected["p95_absolute_rgb"] + p95_tolerance
                problems = []
                if actual["changed_pixels"] > changed_limit:
                    problems.append(f"changed pixels {actual['changed_pixels']} > {changed_limit}")
                if actual["mean_absolute_rgb"] > mean_limit:
                    problems.append(f"mean RGB error {actual['mean_absolute_rgb']:.4f} > {mean_limit:.4f}")
                if actual["p95_absolute_rgb"] > p95_limit:
                    problems.append(f"p95 RGB error {actual['p95_absolute_rgb']:.1f} > {p95_limit:.1f}")
                if problems:
                    failures.append(f"{relative_path}: " + "; ".join(problems))

        self.assertFalse(failures, "SVG render regression:\n" + "\n".join(failures))


if __name__ == "__main__":
    unittest.main(verbosity=2)
