#!/usr/bin/env python3
"""Check mappings.csv against the files of the RenderPark Turbo C++ port.

Adapted from VITRAL's turboc/scripts/checkMappings83.py. map_to_83.py renames
only the files of the table, so every file of the DOS payload needs a row. In
the files that git tracks (and the new ones it does not ignore) of turboc/ and
../etc, this script finds:

  missing     files of the payload without a row.  Host only, and so without
              rows: scripts/ (shell and Python host scripts, the mapping tools
              among them, which must keep their names to undo a mapping),
              mappings.csv (the table itself) and any __pycache__ folder
  stale       rows of files that are not in the port (or in ../etc) any more
  not 8.3     target paths with a part that is not an 8.3 DOS name
  collision   two files or folders with one target path, in any case
  object      two sources with one object name among the sources linked into
              one program (the DOS build puts the objects in one folder): the
              libraries base/src/main and rpkBase/src/main, and each program of
              testsuite/ (<program>/src) with them
  path        target folders longer than the DOS limit of 63 characters under
              C:\\RPKCPP\\TURBOC (and C:\\RPKCPP\\ETC for ../etc)
  vitral      rows of base/ (the VITRAL subset) that are not the row of the
              same file in VITRAL's turboc/scripts/mappings_83.csv, so that
              base/ and its includes map as in VITRAL (checked when the VITRAL
              checkout is found: --vitral, $VITRAL_CHECKOUT or ~/VITRAL/vitral)

With --add, it appends a row for each missing file: files of base/ get their
VITRAL row; folders keep the names that the table gives them, a folder of
rpkBase/src/main takes the name of the same folder of base/src/main in VITRAL,
and other new folders and files get an abbreviation of the words of their
names, with a digit replacing the last character when the name is taken.
Check the new rows: a better abbreviation is welcome.
"""
import argparse
import csv
import re
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True  # no scripts/__pycache__ in the port
sys.path.insert(0, str(Path(__file__).resolve().parent))
from map_to_83 import build_node_map, default_vitral_checkout, load_mappings  # noqa: E402

NAME_83 = re.compile(r"[A-Za-z0-9_$~-]{1,8}(\.[A-Za-z0-9_$~-]{1,3})?")
WORD = re.compile(r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|\d+")
DOS_ROOT = "C:\\RPKCPP\\TURBOC\\"
DOS_PATH_LIMIT = 63
HOST_ONLY_FOLDERS = ("scripts/",)
HOST_ONLY_FILES = {"mappings.csv"}
LIBRARIES = ("base/src/main/", "rpkBase/src/main/")
VITRAL_MAPPINGS = "turboc/scripts/mappings_83.csv"
MIRRORED = "rpkBase/"
OBJECT_EXTS = (".cpp", ".c")


def listed_files(folder: Path):
    if not folder.is_dir():
        return []
    listed = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "."], cwd=folder,
                            check=True, capture_output=True, text=True).stdout.split("\n")
    return [rel for rel in listed if rel and (folder / rel).is_file()]


def port_files(port_root: Path):
    """Files of the port (and of ../etc) that need a row"""
    files = [rel for rel in listed_files(port_root)
             if not rel.startswith(HOST_ONLY_FOLDERS) and rel not in HOST_ONLY_FILES
             and "__pycache__/" not in rel]
    files += ["../etc/" + rel for rel in listed_files(port_root.parent / "etc")]
    return sorted(files)


def abbreviation(name: str, size: int) -> str:
    """At most size characters of the words of name, the first ones first"""
    words = [w.upper() for w in WORD.findall(name)] or [re.sub(r"[^A-Za-z0-9]", "", name).upper() or "X"]
    if len("".join(words)) <= size:
        return "".join(words)
    words = words[:size]
    taken = [1] * len(words)
    left = size - len(words)
    while left > 0:
        grown = False
        for i, word in enumerate(words):
            if left > 0 and taken[i] < len(word):
                taken[i] += 1
                left -= 1
                grown = True
        if not grown:
            break
    return "".join(word[:n] for word, n in zip(words, taken))


def unique(name: str, taken) -> str:
    if name.upper() not in taken:
        return name
    for digit in range(1, 100):
        suffix = str(digit)
        candidate = name[:8 - len(suffix)] + suffix
        if candidate.upper() not in taken:
            return candidate
    raise RuntimeError(f"No free 8.3 name for {name}")


def stem_and_extension(name: str):
    if "." in name.lstrip("."):
        stem, extension = name.rsplit(".", 1)
        return stem, extension
    return name, ""


def object_stem(target: str) -> str:
    return stem_and_extension(target.rsplit("/", 1)[-1])[0].upper()


def object_group(src: str):
    """Library or program whose objects src belongs to, or None"""
    if not src.endswith(OBJECT_EXTS):
        return None
    if src.startswith(LIBRARIES):
        return "libraries"
    if src.startswith("testsuite/") and "/src/" in src:
        return src.split("/src/", 1)[0]
    return None


def load_vitral_rows(vitral: Path):
    path = vitral / VITRAL_MAPPINGS
    if not path.is_file():
        return None
    return dict(load_mappings(path))


def propose(missing, mappings, vitral_rows):
    """Rows for the missing files: (old_path, new_path_8_3, old_name, new_name_8_3)"""
    nodes = build_node_map(mappings)
    vitral_nodes = build_node_map(vitral_rows.items()) if vitral_rows else {}
    # Names in use in each target folder, and object names of each group
    used = {}
    for node, target in nodes.items():
        if node:
            folder = target.rsplit("/", 1)[0] if "/" in target else ""
            used.setdefault(folder, set()).add(target.rsplit("/", 1)[-1].upper())
    objects = {}
    for src, dst in mappings:
        if object_group(src):
            objects.setdefault(object_group(src), set()).add(object_stem(dst))
    # (target folder, source stem) -> target stem, so that X.h and X.cpp match
    stems = {(dst.rsplit("/", 1)[0] if "/" in dst else "", stem_and_extension(src.rsplit("/", 1)[-1])[0]):
             stem_and_extension(dst.rsplit("/", 1)[-1])[0] for src, dst in mappings}
    rows = []
    for rel in missing:
        parts = rel.split("/")
        if rel.startswith("base/") and vitral_rows and rel in vitral_rows:
            target = vitral_rows[rel]
            parent = target.rsplit("/", 1)[0]
            for depth in range(1, len(parts) + 1):
                nodes.setdefault("/".join(parts[:depth]), "/".join(target.split("/")[:depth]))
            used.setdefault(parent, set()).add(target.rsplit("/", 1)[-1].upper())
            rows.append((rel, target, parts[-1], target.rsplit("/", 1)[-1]))
            continue
        target = []
        for depth in range(1, len(parts)):
            folder = "/".join(parts[:depth])
            if folder not in nodes:
                parent = "/".join(target)
                mirror = "base/" + folder[len(MIRRORED):] if folder.startswith(MIRRORED) else None
                if parts[depth - 1] == "..":
                    short = ".."
                elif mirror in vitral_nodes:
                    short = vitral_nodes[mirror].rsplit("/", 1)[-1]
                else:
                    short = abbreviation(parts[depth - 1], 8)
                nodes[folder] = (parent + "/" if parent else "") + unique(short, used.setdefault(parent, set()))
                used[parent].add(nodes[folder].rsplit("/", 1)[-1].upper())
            target = nodes[folder].split("/")
        parent = "/".join(target)
        stem, extension = stem_and_extension(parts[-1])
        key = (parent, stem)
        group = object_group(rel)
        if key not in stems:
            short = abbreviation(stem, 8)
            # Folder names and the stems of other files of the folder
            taken = {name.split(".")[0] for name in used.setdefault(parent, set())}
            if group:
                taken |= objects.get(group, set())
                if group != "libraries":
                    taken |= objects.get("libraries", set())
            stems[key] = unique(short, taken)
        if group:
            objects.setdefault(group, set()).add(stems[key].upper())
        name = stems[key] + ("." + extension[:3].upper() if extension else "")
        if name.upper() in used.setdefault(parent, set()):
            raise RuntimeError(f"No free 8.3 name for {rel}: {name}")
        used[parent].add(name.upper())
        nodes[rel] = (parent + "/" if parent else "") + name
        rows.append((rel, nodes[rel], parts[-1], name))
    return rows


def dos_folder(dst: str) -> str:
    """DOS path of the folder of a target path"""
    folder = dst.rsplit("/", 1)[0] if "/" in dst else ""
    if folder.startswith("../"):
        return DOS_ROOT.rsplit("\\", 2)[0] + "\\" + folder[3:].replace("/", "\\")
    return DOS_ROOT + folder.replace("/", "\\") if folder else DOS_ROOT.rstrip("\\")


def check(port_root: Path, mappings, vitral_rows):
    findings = []
    files = port_files(port_root)
    mapped = {src for src, _dst in mappings}
    missing = [rel for rel in files if rel not in mapped]
    findings += [f"missing: {rel}" for rel in missing]
    findings += [f"stale: {src}" for src, _dst in mappings if not (port_root / src).is_file()]
    nodes = build_node_map(mappings)
    targets = {}
    for src, dst in nodes.items():
        key = dst.upper()
        if key in targets and targets[key] != src:
            findings.append(f"collision: {targets[key]} / {src} -> {dst}")
        targets.setdefault(key, src)
    objects = {}
    long_folders = set()
    for src, dst in mappings:
        if not all(NAME_83.fullmatch(part) for part in dst.split("/") if part != ".."):
            findings.append(f"not 8.3: {src} -> {dst}")
        group = object_group(src)
        if group:
            stem = object_stem(dst)
            for other_group in ({group, "libraries"} if group != "libraries" else {group}):
                other = objects.get((other_group, stem))
                if other and other != src:
                    findings.append(f"object: {other} / {src} -> {stem}.OBJ")
            objects.setdefault((group, stem), src)
        folder = dos_folder(dst)
        if len(folder) > DOS_PATH_LIMIT and folder not in long_folders:
            long_folders.add(folder)
            findings.append(f"path: {folder} ({len(folder)} characters)")
        if vitral_rows is not None and src.startswith("base/") and vitral_rows.get(src) != dst:
            findings.append(f"vitral: {src} -> {dst} (VITRAL: {vitral_rows.get(src)})")
    return missing, findings


def main():
    script_dir = Path(__file__).resolve().parent
    port_root = script_dir.parent
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0],
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--csv", default=str(port_root / "mappings.csv"), help="Path to mappings.csv")
    parser.add_argument("--vitral", help="VITRAL checkout (default: $VITRAL_CHECKOUT, or ~/VITRAL/vitral)")
    parser.add_argument("--add", action="store_true", help="Append a row for each missing file")
    args = parser.parse_args()
    csv_path = Path(args.csv).resolve()
    vitral = Path(args.vitral) if args.vitral else default_vitral_checkout()
    vitral_rows = load_vitral_rows(vitral)
    if vitral_rows is None:
        print(f"[note] no {VITRAL_MAPPINGS} in {vitral}: the rows of base/ are not compared with VITRAL's")
    mappings = load_mappings(csv_path)
    build_node_map(mappings)  # Consistent folders, same depth
    missing, findings = check(port_root, mappings, vitral_rows)
    if args.add and missing:
        rows = propose(missing, mappings, vitral_rows)
        with csv_path.open("a", newline="", encoding="utf-8") as f:
            csv.writer(f, lineterminator="\n").writerows(rows)
        for rel, dst, _old, _new in rows:
            print(f"added: {rel} -> {dst}")
        mappings = load_mappings(csv_path)
        build_node_map(mappings)
        missing, findings = check(port_root, mappings, vitral_rows)
    for finding in findings:
        print(finding)
    print(f"{len(mappings)} rows, {len(findings)} findings")
    return 1 if findings else 0


if __name__ == "__main__":
    raise SystemExit(main())
