#!/usr/bin/env python3

"""
include-cleaner.py

C++ include optimizer.

Requirements:
    Python 3
    GCC or Clang

Features:
    - Remove unused includes
    - Test header files independently
    - Replace wrapper includes with direct includes
    - Syntax-only compilation
    - No linker or build-system dependency
"""

import argparse
import os
import re
import shlex
import shutil
import subprocess
import tempfile

from pathlib import Path


SOURCE_EXTENSIONS = {".cpp", ".cc", ".cxx", ".c"}
HEADER_EXTENSIONS = {".h", ".hh", ".hpp", ".hxx"}

INCLUDE_RE = re.compile(
    r'^([ \t]*)#[ \t]*include[ \t]*([<"])([^>"]+)[>"]([ \t]*)$'
)

CONDITIONAL_RE = re.compile(
    r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b'
)


def log(message):
    print(message, flush=True)


class IncludeCleaner:

    def __init__(
        self,
        compiler="g++",
        standard="c++17",
        flags=None,
        apply=False,
        transitive=False,
        verbose=False
    ):
        self.compiler = compiler
        self.standard = standard
        self.flags = self.normalize_flags(flags or [])
        self.apply = apply
        self.transitive = transitive
        self.verbose = verbose

    def normalize_flags(self, flags):
        """Resolve relative include paths against the invocation directory."""

        result = []
        i = 0

        while i < len(flags):
            arg = flags[i]

            if arg in ("-I", "-isystem", "-iquote"):
                if i + 1 < len(flags):
                    path = Path(flags[i + 1]).resolve()
                    result.extend([arg, str(path)])
                    i += 2
                    continue

            elif arg.startswith("-I") and len(arg) > 2:
                path = Path(arg[2:]).resolve()
                result.append("-I" + str(path))

            else:
                result.append(arg)

            i += 1

        return result

    # ---------------------------------------------------------
    # Compiler
    # ---------------------------------------------------------

    def compile_test(self, original, content, header=False):

        original = original.resolve()

        temp_dir = Path(tempfile.mkdtemp(
            prefix=".include-cleaner-",
            dir=original.parent
        ))

        try:

            if header:

                # Preserve the original filename and extension.
                temp_header = temp_dir / original.name

                temp_header.write_text(
                    content,
                    encoding="utf-8"
                )

                # Compile a translation unit including the temporary header.
                temp_source = temp_dir / "test.cpp"

                temp_source.write_text(
                    '#include "' + str(temp_header) + '"\n'
                    'int main() { return 0; }\n',
                    encoding="utf-8"
                )

                source = temp_source

            else:

                source = temp_dir / original.name

                source.write_text(
                    content,
                    encoding="utf-8"
                )

            command = [
                self.compiler,
                "-std=" + self.standard,
                "-fsyntax-only",
                *self.flags,
                str(source)
            ]

            if self.verbose:
                log("  $ " + shlex.join(command))

            result = subprocess.run(
                command,
                cwd=original.parent,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True
            )

            return result.returncode == 0, result.stderr

        except (OSError, subprocess.SubprocessError) as exc:
            return False, str(exc)

        finally:
            shutil.rmtree(temp_dir, ignore_errors=True)

    # ---------------------------------------------------------
    # Include parsing
    # ---------------------------------------------------------

    def parse_includes(self, content):

        result = []
        lines = content.splitlines(keepends=True)

        directives = []

        for index, line in enumerate(lines):
            match = re.match(
                r'^\s*#\s*(\w+)\s*(.*)',
                line.rstrip("\r\n")
            )

            if match:
                directives.append((
                    index,
                    match.group(1),
                    match.group(2).strip()
                ))

        # Detect conventional outer include guard.
        guard = None

        if len(directives) >= 2:
            first = directives[0]
            second = directives[1]

            if first[1] == "ifndef" and second[1] == "define":
                if first[2].split()[0] == second[2].split()[0]:
                    guard = first[2].split()[0]

        depth = 0
        offset = 0

        for index, line in enumerate(lines):

            stripped = line.rstrip("\r\n")

            directive = re.match(
                r'^\s*#\s*(\w+)\s*(.*)',
                stripped
            )

            if directive:
                command = directive.group(1)
                argument = directive.group(2).strip()

                # Ignore the outer include guard.
                if guard and index == directives[0][0]:
                    offset += len(line)
                    continue

                if guard and index == directives[1][0]:
                    offset += len(line)
                    continue

                if command in ("if", "ifdef", "ifndef"):
                    depth += 1

                elif command == "endif":
                    depth = max(0, depth - 1)

                    # Closing outer include guard.
                    if guard and depth == 0:
                        offset += len(line)
                        continue

            match = INCLUDE_RE.match(stripped)

            if match and depth == 0:

                result.append({
                    "index": index,
                    "start": offset,
                    "end": offset + len(stripped),
                    "line": line,
                    "indent": match.group(1),
                    "delimiter": match.group(2),
                    "name": match.group(3),
                    "conditional": False
                })

            offset += len(line)

        return result

    # ---------------------------------------------------------
    # File handling
    # ---------------------------------------------------------

    def resolve_include(self, include, parent):

        name = include["name"]

        candidates = []

        if include["delimiter"] == '"':
            candidates.append(parent / name)

        for flag in self.flags:

            if flag.startswith("-I") and len(flag) > 2:
                candidates.append(Path(flag[2:]) / name)

        candidates.extend(
            Path(self.flags[i + 1]) / name
            for i, flag in enumerate(self.flags[:-1])
            if flag == "-I"
        )

        for candidate in candidates:

            if candidate.is_file():
                return candidate.resolve()

        return None

    def read_file(self, path):

        return path.read_text(encoding="utf-8")

    # ---------------------------------------------------------
    # Dependency inspection
    # ---------------------------------------------------------

    def direct_dependencies(self, header):

        content = self.read_file(header)
        dependencies = []

        for include in self.parse_includes(content):

            resolved = self.resolve_include(include, header.parent)

            if resolved:
                dependencies.append({
                    "name": include["name"],
                    "delimiter": include["delimiter"],
                    "resolved": resolved
                })

        return dependencies

    # ---------------------------------------------------------
    # Optimization
    # ---------------------------------------------------------

    def optimize(self, path):

        path = path.resolve()

        if path.is_dir():
            return

        if not path.is_file():
            log(f"ERROR: File not found: {path}")
            return

        if path.suffix not in SOURCE_EXTENSIONS | HEADER_EXTENSIONS:
            return

        original = self.read_file(path)
        content = original

        is_header = path.suffix in HEADER_EXTENSIONS

        log(f"\nAnalyzing: {path}")

        # First test: standalone header.

        if is_header:

            ok, error = self.compile_test(
                path, content, header=True
            )

            if not ok:
                log("ERROR: Header does not compile standalone.")
                log(error[-2000:])
                return

            log("Standalone header test: OK")

        # -----------------------------------------------------
        # Pass 1: Remove unused includes.
        # -----------------------------------------------------

        includes = self.parse_includes(content)

        for index in reversed(range(len(includes))):

            current = self.parse_includes(content)

            if index >= len(current):
                continue

            include = current[index]

            line = include["line"]
            replacement = (
                include["indent"] + "// " +
                line[len(include["indent"]):].rstrip("\r\n")
            )

            candidate = (
                content[:include["start"]]
                + replacement
                + content[include["end"]:]
            )

            ok, error = self.compile_test(
                path, candidate, header=is_header
            )

            if ok:

                content = candidate
                log(f"  UNUSED:   {line.strip()}")

            else:

                log(f"  REQUIRED: {line.strip()}")

                if self.verbose:
                    log(error[-1000:])

        # -----------------------------------------------------
        # Pass 2: Replace wrapper includes.
        # -----------------------------------------------------

        if self.transitive:

            for _ in range(10):

                changed = False
                includes = self.parse_includes(content)

                for index in reversed(range(len(includes))):

                    include = includes[index]

                    resolved = self.resolve_include(
                        include, path.parent
                    )

                    if not resolved:
                        continue

                    dependencies = self.direct_dependencies(
                        resolved
                    )

                    if not dependencies:
                        continue

                    # Generate replacement.
                    replacement_lines = []

                    for dep in dependencies:

                        opening = dep["delimiter"]

                        closing = '"' if opening == '"' else ">"

                        relative_name = os.path.relpath(
                            dep["resolved"],
                            path.parent
                        )

                        replacement_lines.append(
                            include["indent"]
                            + "#include "
                            + '"'
                            + relative_name
                            + '"'
                        )

                    replacement = "\n".join(replacement_lines)

                    candidate = (
                        content[:include["start"]]
                        + replacement
                        + content[include["end"]:]
                    )

                    ok, error = self.compile_test(
                        path, candidate, header=is_header
                    )

                    if ok:

                        content = candidate
                        changed = True

                        log(
                            f"  REPLACED: {include['name']} "
                            f"with {len(dependencies)} includes"
                        )

                if not changed:
                    break

        # -----------------------------------------------------
        # Final validation.
        # -----------------------------------------------------

        if content == original:
            log("No changes.")
            return

        ok, error = self.compile_test(
            path, content, header=is_header
        )

        if not ok:

            log("ERROR: Final compilation failed.")
            log(error[-2000:])
            log("Original file remains unchanged.")
            return

        log("Final syntax check: OK")

        if not self.apply:

            log("Dry-run: changes NOT written.")
            return

        backup = path.with_suffix(path.suffix + ".bak")

        if backup.exists():
            log(f"ERROR: Backup already exists: {backup}")
            log("Original file remains unchanged.")
            return

        shutil.copy2(path, backup)

        path.write_text(
            content,
            encoding="utf-8"
        )

        log(f"Written: {path}")
        log(f"Backup:  {backup}")

def collect_files(paths, recursive=False, excludes=None):

    excludes = set(excludes or [])
    result = []

    for entry in paths:

        path = Path(entry).resolve()

        if path.is_file():
            if path.suffix in SOURCE_EXTENSIONS | HEADER_EXTENSIONS:
                result.append(path)
            continue

        if not path.is_dir():
            continue

        if recursive:
            for file in path.rglob("*"):

                if not file.is_file():
                    continue

                if file.suffix not in SOURCE_EXTENSIONS | HEADER_EXTENSIONS:
                    continue

                relative = file.relative_to(path)

                if any(part in excludes for part in relative.parts):
                    continue

                result.append(file.resolve())

        else:
            for file in path.iterdir():

                if file.is_file() and file.suffix in (
                    SOURCE_EXTENSIONS | HEADER_EXTENSIONS
                ):
                    result.append(file.resolve())

    return sorted(set(result))

# -------------------------------------------------------------
# CLI
# -------------------------------------------------------------

def main():

    parser = argparse.ArgumentParser(
        description="C++ Include Cleaner"
    )

    parser.add_argument(
        "files",
        nargs="+",
        help="C++ source and header files"
    )

    parser.add_argument(
        "--compiler",
        default="g++",
        help="Compiler (default: g++)"
    )

    parser.add_argument(
        "--std",
        default="c++17",
        help="C++ standard (default: c++17)"
    )

    parser.add_argument(
        "--transitive",
        action="store_true",
        help="Replace wrapper includes"
    )

    parser.add_argument(
        "--apply",
        action="store_true",
        help="Apply changes"
    )

    parser.add_argument(
        "--verbose",
        action="store_true"
    )

    parser.add_argument(
        "-r", "--recursive",
        action="store_true",
        help="Recursively scan directories"
    )

    parser.add_argument(
        "--exclude",
        action="append",
        default=[],
        help="Directory to exclude (can be specified multiple times)"
    )

    args, unknown = parser.parse_known_args()

    flags = unknown

    cleaner = IncludeCleaner(
        compiler=args.compiler,
        standard=args.std,
        flags=flags,
        apply=args.apply,
        transitive=args.transitive,
        verbose=args.verbose
    )

    files = collect_files(
        args.files,
        recursive=args.recursive,
        excludes=args.exclude
    )

    log(f"Found {len(files)} C++ files.")

    for filename in files:
        cleaner.optimize(filename)

if __name__ == "__main__":
    main()
