"""Audit and package the Riffline source release without local working artifacts."""

import argparse
import csv
import gzip
import hashlib
import io
import json
from pathlib import Path
import tarfile


ROOT = Path(__file__).resolve().parents[1]
ROOT_FILES = {"CMakeLists.txt", "README.md", "Riffline.desktop", ".gitignore", "run-pedal.sh"}
DIRECTORIES = {
    ".github": "Build and documentation verification",
    "assets": "Product identity",
    "docs": "Release guides, engineering records, and final agile artifacts",
    "HW": "Board sources, libraries, and fabrication references",
    "include": "Runtime interfaces",
    "lvgl_ui": "Native touchscreen application",
    "plugins": "Bundled Octave plugin metadata",
    "scripts": "Build, install, session, and release tooling",
    "src": "Audio engine and local controls",
    "tests": "Release regression tests and LV2 fixture",
}
LOCAL_DIRECTORIES = {".git", "build", "dist", ".venv", "__pycache__", "data", "models"}
RELEASE_METADATA = {"MANIFEST.sha256"}
SOURCE_SUFFIXES = {
    ".github": {".yml", ".yaml"},
    "assets": {".svg", ".png", ".ico"},
    "docs": {".md", ".xlsx", ".puml", ".svg", ".yml", ".txt", ".py", ".pdf", ".png"},
    "HW": {".md", ".lib", ".dcm", ".csv", ".net", ".ipc", ".kicad_pro", ".kicad_sch", ".kicad_pcb",
           ".kicad_mod", ".png", ".html", ".stp", ".step", ".zip", ".pdf", ".pro", ".sch", ".json"},
    "include": {".h"},
    "plugins": {".ttl"},
    "scripts": {".sh", ".py"},
    "src": {".c"},
    "tests": {".c", ".sh", ".py", ".ttl"},
}
HARDWARE_NAMES = {".gitignore", "fp-lib-table", "sym-lib-table", "Raspberry_addon"}


def generated(path):
    return (any(part in {"__pycache__", "node_modules", "backups"} or part.endswith("-backups")
                for part in path.parts)
            or path.suffix in {".pyc", ".pyo", ".kicad_prl", ".bck"}
            or path.name == "fp-info-cache" or path.name.startswith("_autosave-")
            or path.name.endswith(".inspect.ndjson")
            or ".kicad_mod~" in path.name or path.name.endswith("_bk2.kicad_pcb"))


def inventory():
    unexpected = sorted(p.name for p in ROOT.iterdir()
                        if p.name not in ROOT_FILES | DIRECTORIES.keys() | LOCAL_DIRECTORIES | RELEASE_METADATA)
    if unexpected:
        raise ValueError("Unclassified release-root entries: " + ", ".join(unexpected))
    files = []
    for name in sorted(ROOT_FILES | DIRECTORIES.keys()):
        item = ROOT / name
        if not item.exists():
            raise ValueError(f"Missing release input: {name}")
        candidates = sorted(item.rglob("*")) if item.is_dir() else [item]
        for path in candidates:
            relative = path.relative_to(ROOT)
            if generated(relative):
                continue
            if path.is_symlink():
                raise ValueError(f"Symlink requires release review: {relative}")
            if not path.is_file():
                continue
            if relative.parts[0] == "lvgl_ui":
                classified = relative.name in {"CMakeLists.txt", "README.md", "main.c"}
            elif len(relative.parts) == 1:
                classified = relative.name in ROOT_FILES
            else:
                classified = (relative.suffix.lower() in SOURCE_SUFFIXES.get(relative.parts[0], set())
                              or relative.parts[0] == "HW" and relative.name in HARDWARE_NAMES)
            if not classified:
                raise ValueError(f"Unclassified release file: {relative}")
            data = path.read_bytes()
            purpose = DIRECTORIES.get(relative.parts[0], "Product entry point or build configuration")
            files.append((relative.as_posix(), data, hashlib.sha256(data).hexdigest(), purpose, path.stat().st_mode & 0o111))
    return sorted(files)


def package(files, output):
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("wb") as raw, gzip.GzipFile(fileobj=raw, filename="", mode="wb", mtime=0) as compressed:
        with tarfile.open(fileobj=compressed, mode="w") as archive:
            manifest = "".join(f"{digest}  {name}\n" for name, _, digest, _, _ in files).encode()
            entries = [(name, data, executable) for name, data, _, _, executable in files]
            entries.append(("MANIFEST.sha256", manifest, False))
            for name, data, executable in entries:
                entry = tarfile.TarInfo("riffline/" + name)
                entry.size = len(data)
                entry.mode = 0o755 if executable else 0o644
                archive.addfile(entry, io.BytesIO(data))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="Write an audited source tar.gz")
    parser.add_argument("--manifest", type=Path, help="Write file purposes and SHA256 hashes as CSV")
    args = parser.parse_args()
    try:
        files = inventory()
    except ValueError as error:
        parser.exit(1, str(error) + "\n")
    if args.manifest:
        args.manifest.parent.mkdir(parents=True, exist_ok=True)
        with args.manifest.open("w", newline="") as output:
            writer = csv.writer(output)
            writer.writerow(["Path", "Bytes", "SHA256", "Release purpose"])
            writer.writerows((name, len(data), digest, purpose) for name, data, digest, purpose, _ in files)
    if args.output:
        package(files, args.output)
    counts = {}
    for name, _, _, _, _ in files:
        group = name.split("/")[0] if "/" in name else "Root"
        counts[group] = counts.get(group, 0) + 1
    print(json.dumps({"files": len(files), "bytes": sum(len(data) for _, data, _, _, _ in files),
                      "groups": counts, "archive": str(args.output) if args.output else None}, indent=2))


if __name__ == "__main__":
    main()
