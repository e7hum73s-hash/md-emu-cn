#!/usr/bin/env python3
"""Apply this source extension only to its pinned upstream revision."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description="Apply MD.emu Chinese RAM-search source")
    parser.add_argument("source", type=Path, help="Clean checkout of the pinned upstream revision")
    parser.add_argument("--check", action="store_true", help="Validate without modifying files")
    args = parser.parse_args()
    target = args.source.resolve()
    manifest = json.loads((ROOT / "manifest.json").read_text(encoding="utf-8"))
    head = subprocess.check_output(["git", "-C", str(target), "rev-parse", "HEAD"], text=True).strip()
    if head != manifest["upstream_commit"]:
        raise RuntimeError("Upstream revision mismatch: " + head)
    pending = []
    for entry in manifest["files"]:
        rel = Path(entry["path"])
        if rel.is_absolute() or ".." in rel.parts:
            raise RuntimeError("Unsafe manifest path")
        dest = (target / rel).resolve()
        if not dest.is_relative_to(target):
            raise RuntimeError("Path escapes source checkout")
        overlay = ROOT / "overlay" / rel
        if digest(overlay) != entry["modified_sha256"]:
            raise RuntimeError("Modified source checksum mismatch: " + str(rel))
        if dest.exists() and digest(dest) == entry["modified_sha256"]:
            continue
        expected = entry["original_sha256"]
        if expected is None:
            if dest.exists():
                raise RuntimeError("Refusing to replace an existing added file: " + str(rel))
        elif not dest.exists() or digest(dest) != expected:
            raise RuntimeError("Upstream file was changed: " + str(rel))
        pending.append((overlay, dest))
    # Validate the entire source set before performing any writes.
    if not args.check:
        for origin, dest in pending:
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(origin.read_bytes())
    print(("Checked" if args.check else "Applied") + " " + str(len(pending)) + " source files")

if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        print("ERROR: " + str(error), file=sys.stderr)
        sys.exit(1)
