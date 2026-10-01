#!/usr/bin/env python3
"""Write reproducibility metadata for one DIAL experiment run."""

from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import platform
import subprocess
import sys


PROJECT_ROOT = Path(__file__).resolve().parents[1]


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def command_output(command: list[str]) -> str:
    completed = subprocess.run(
        command,
        cwd=PROJECT_ROOT,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        check=False,
    )
    return completed.stdout.strip()


def first_line(command: list[str]) -> str:
    output = command_output(command)
    return output.splitlines()[0] if output else ""


def parse_field(raw: str) -> tuple[str, str]:
    key, separator, value = raw.partition("=")
    if not separator or not key:
        raise argparse.ArgumentTypeError("fields must use KEY=VALUE")
    return key, value


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--experiment", required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--data-dir", type=Path)
    parser.add_argument("--manifest", type=Path)
    parser.add_argument(
        "--code-archive", type=Path, help="Optional source archive to checksum."
    )
    parser.add_argument("--field", action="append", type=parse_field, default=[])
    parser.add_argument("--command", nargs=argparse.REMAINDER, default=[])
    return parser.parse_args()


def optional_file(path: Path | None) -> dict[str, str] | None:
    if path is None:
        return None
    resolved = path.expanduser().resolve()
    if not resolved.is_file():
        return {"path": str(resolved), "status": "missing"}
    return {
        "path": str(resolved),
        "sha256": sha256(resolved),
        "status": "present",
    }


def main() -> None:
    args = parse_args()
    output = args.output.expanduser().resolve()
    data_dir = (
        args.data_dir.expanduser().resolve()
        if args.data_dir is not None
        else None
    )
    git_status = command_output(["git", "status", "--porcelain"])
    payload = {
        "schema_version": 1,
        "experiment": args.experiment,
        "created_at_utc": datetime.now(timezone.utc).isoformat(),
        "command": args.command,
        "code_archive": optional_file(args.code_archive),
        "data": {
            "directory": str(data_dir) if data_dir is not None else None,
            "manifest": optional_file(args.manifest),
        },
        "git": {
            "branch": command_output(["git", "branch", "--show-current"]),
            "head": command_output(["git", "rev-parse", "HEAD"]),
            "dirty": bool(git_status),
        },
        "system": {
            "platform": platform.platform(),
            "python": sys.version.split()[0],
            "cmake": first_line(["cmake", "--version"]),
            "compiler": first_line(["g++", "--version"]),
        },
        "parameters": dict(args.field),
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )
    print(f"wrote provenance: {output}")


if __name__ == "__main__":
    main()
