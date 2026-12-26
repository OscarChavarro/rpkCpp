#!/usr/bin/env python3
"""Validate a RenderPark turboc tree mapped to 8.3 names by map_to_83.py.

Adapted from VITRAL's turboc/scripts/validateDos83.py, with the include check
that its README asks for. ROOT is the mapped turboc/ folder (its ../ETC is
checked too when present). The DOS payload is every file under ROOT but the
host only ones, which map_to_83.py leaves with their long names: scripts/, cmake/,
mappings.csv, output/ and the build folders (build, build_*). It checks:

  - every part of every path of the payload is an 8.3 DOS name
  - no two paths differ only in case
  - folders within the DOS limit of 63 characters under C:\\RPKCPP\\TURBOC
    (and C:\\RPKCPP\\ETC)
  - the payload is the target of every row of mappings.csv plus the files
    that map_to_83.py generates (java/io/NAMES83.H), nothing more or less
  - every quoted #include of the sources (.cpp, .h, .txx, .c) names an
    existing file, found as Turbo C++ on DOS does (in any case): from the
    folder of the includer, and then from the include folders of the build
    (rpkBase/src/main for rpkBase/; <program>/src and rpkBase/src/main for
    each program of testsuite/), mapped with mappings.csv, or else a header of
    VITRAL, from its base/src/main: with the DOS names of the table of the
    VITRAL checkout (--vitral, $VITRAL_HOME or ~/VITRAL/vitral), as the mapped
    VITRAL is another tree; a few conditional includes of headers that are not
    in the port (ABSENT_BY_DESIGN) are counted apart

With --long it checks instead the includes of a tree with the long names
(the same rules, case sensitive), as a baseline for the mapped one.
"""
import argparse
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True  # no scripts/__pycache__ in the port
sys.path.insert(0, str(Path(__file__).resolve().parent))
from map_to_83 import (NAMES_HEADER, SOURCE_EXTS, VITRAL_MAIN, build_node_map,  # noqa: E402
                       default_vitral_checkout, load_mappings, load_vitral_main_rows, names_folder)

NAME_83 = re.compile(r"[A-Za-z0-9_$~-]{1,8}(\.[A-Za-z0-9_$~-]{1,3})?")
QUOTED_INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*"([^"\r\n]+)"', re.M)
DOS_ROOT = "C:\\RPKCPP\\TURBOC"
DOS_PATH_LIMIT = 63
HOST_ONLY = {"scripts", "cmake", "mappings.csv", "output"}
# Include folders of each part of the port (long names), most specific first
RPK_BASE_ROOTS = ["rpkBase/src/main"]
# Includes, under preprocessor conditions that the RenderPark DOS build does
# not set, of headers that are not in the port: the OpenGL renderer (not in
# the Turbo C++ port)
ABSENT_BY_DESIGN = {
    "vsdk/toolkit/render/opengl/RenderOpenGL.h",
}


def is_build_folder(name: str) -> bool:
    lower = name.lower()
    return lower == "build" or lower.startswith("build_")


def payload(root: Path):
    """Relative paths (folders and files) of the DOS payload under root"""
    entries = []
    stack = [(root, "")]
    while stack:
        folder, rel = stack.pop()
        for entry in sorted(folder.iterdir()):
            name = entry.name
            if not rel and name in HOST_ONLY or entry.is_dir() and is_build_folder(name):
                continue
            path = f"{rel}/{name}" if rel else name
            entries.append((path, entry.is_dir()))
            if entry.is_dir():
                stack.append((entry, path))
    return entries


def include_roots(rel_long: str):
    """Include folders (long names) of the build for a source of the port"""
    if rel_long.startswith("rpkBase/"):
        return RPK_BASE_ROOTS
    if rel_long.startswith("testsuite/") and "/src/" in rel_long:
        return [rel_long.split("/src/", 1)[0] + "/src"] + RPK_BASE_ROOTS
    return []


class Resolver:
    """Finds files under root by relative path, in any case on DOS"""

    def __init__(self, root: Path, ignore_case: bool):
        self.root = root
        self.ignore_case = ignore_case
        self.listing = {}

    def names(self, folder: Path):
        if folder not in self.listing:
            entries = list(folder.iterdir()) if folder.is_dir() else []
            self.listing[folder] = {(e.name.upper() if self.ignore_case else e.name): e for e in entries}
        return self.listing[folder]

    def find(self, base: Path, spelling: str):
        cur = base
        for part in re.split(r"[/\\]", spelling):
            if part in ("", "."):
                continue
            if part == "..":
                cur = cur.parent
                continue
            cur = self.names(cur).get(part.upper() if self.ignore_case else part)
            if cur is None:
                return None
        return cur if cur.is_file() else None


def check_includes(root: Path, sources, roots_of, vitral_headers, ignore_case: bool):
    """(number of quoted includes, unresolved ones) of the sources.
    vitral_headers: paths of the headers of VITRAL from its include folder"""
    resolver = Resolver(root, ignore_case)
    count = 0
    unresolved = []
    absent = 0
    for rel, rel_long in sources:
        path = root / rel
        bases = [path.parent] + [root / r for r in roots_of(rel_long)]
        for match in QUOTED_INCLUDE.finditer(path.read_bytes()):
            spelling = match.group(1).decode("latin-1")
            count += 1
            if any(resolver.find(base, spelling) for base in bases):
                continue
            if (spelling.upper() if ignore_case else spelling) in vitral_headers:
                continue
            if spelling in ABSENT_BY_DESIGN:
                absent += 1
            else:
                unresolved.append(f"{rel}: \"{spelling}\"")
    return count, unresolved, absent


def validate_mapped(root: Path, mappings, vitral_rows):
    errors = []
    nodes = build_node_map(mappings)
    entries = payload(root)
    etc = root.parent / "ETC"
    if etc.is_dir():
        entries += [("../ETC", True)] + [("../ETC/" + p, d) for p, d in payload(etc)]
    seen = {}
    longest = 0
    for rel, is_dir in entries:
        key = rel.upper()
        if key in seen and seen[key] != rel:
            errors.append("DOS name collision: " + seen[key] + " / " + rel)
        seen[key] = rel
        if not all(NAME_83.fullmatch(part) for part in rel.split("/") if part != ".."):
            errors.append("Not an 8.3 name: " + rel)
        if is_dir:
            if rel.startswith("../"):
                target = DOS_ROOT.rsplit("\\", 1)[0] + "\\" + rel[3:].replace("/", "\\")
            else:
                target = DOS_ROOT + "\\" + rel.replace("/", "\\")
            longest = max(longest, len(target))
            if len(target) > DOS_PATH_LIMIT:
                errors.append(f"Directory exceeds DOS path limit: {target} ({len(target)} characters)")
    files = {rel for rel, is_dir in entries if not is_dir}
    expected = {dst for src, dst in mappings if not dst.startswith("../") or etc.is_dir()}
    generated = {names_folder(nodes) + "/" + NAMES_HEADER}
    errors += ["Row target missing: " + rel for rel in sorted(expected - files)]
    errors += ["Generated file missing: " + rel for rel in sorted(generated - files)]
    errors += ["File without a row: " + rel for rel in sorted(files - expected - generated)]
    inverse = {dst: src for src, dst in nodes.items()}
    sources = [(rel, inverse.get(rel, inverse.get(rel.rsplit("/", 1)[0], "") + "/" + rel.rsplit("/", 1)[-1]))
               for rel in sorted(files) if Path(rel).suffix.lower() in SOURCE_EXTS]
    vitral_main = build_node_map(vitral_rows)[VITRAL_MAIN]
    vitral_headers = {dst[len(vitral_main) + 1:].upper() for _src, dst in vitral_rows}
    count, unresolved, absent = check_includes(root, sources,
                                               lambda rel_long: [nodes[r] for r in include_roots(rel_long)],
                                               vitral_headers, True)
    errors += ["Unresolved include: " + u for u in unresolved]
    folders = sum(1 for _rel, is_dir in entries if is_dir)
    return errors, (f"Validated {len(files)} DOS files in {folders} folders, {len(sources)} sources with "
                    f"{count} quoted includes ({len(unresolved)} unresolved, {absent} absent by design); "
                    f"longest folder: {longest} characters")


def validate_long(root: Path, vitral_rows):
    sources = []
    for rel, is_dir in payload(root):
        if not is_dir and Path(rel).suffix.lower() in SOURCE_EXTS:
            sources.append((rel, rel))
    vitral_headers = {src[len(VITRAL_MAIN) + 1:] for src, _dst in vitral_rows}
    count, unresolved, absent = check_includes(root, sources, include_roots, vitral_headers, False)
    errors = ["Unresolved include: " + u for u in unresolved]
    return errors, (f"Checked {len(sources)} sources with {count} quoted includes ({len(errors)} unresolved, "
                    f"{absent} absent by design)")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0],
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("root", type=Path, help="turboc folder of the mapped tree")
    parser.add_argument("--csv", type=Path, help="mappings.csv (default: ROOT/mappings.csv)")
    parser.add_argument("--long", action="store_true", help="Check the includes of a tree with long names")
    parser.add_argument("--vitral", type=Path, help="VITRAL checkout (default: $VITRAL_HOME, or ~/VITRAL/vitral)")
    args = parser.parse_args()
    root = args.root.resolve()
    vitral_rows = load_vitral_main_rows(args.vitral or default_vitral_checkout())
    if args.long:
        errors, summary = validate_long(root, vitral_rows)
    else:
        errors, summary = validate_mapped(root, load_mappings(args.csv or root / "mappings.csv"), vitral_rows)
    for error in errors:
        print(error)
    print(summary)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
