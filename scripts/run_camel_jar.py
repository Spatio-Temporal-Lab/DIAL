#!/usr/bin/env python3

from __future__ import annotations

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


PROJECT_ROOT = Path(__file__).resolve().parents[1]
BRIDGE_SOURCE = PROJECT_ROOT / "scripts/camel/CamelBridge.java"
DEFAULT_JAR = PROJECT_ROOT.parent / "camel.jar"
DEFAULT_DATA_DIR = PROJECT_ROOT / "data_set"
DEFAULT_OUTPUT = PROJECT_ROOT / "results/camel/manual/camel_result.tsv"


def program_default(environment_name: str, program: str) -> str | None:
    return os.environ.get(environment_name) or shutil.which(program)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--java", default=program_default("CAMEL_JAVA", "java"))
    parser.add_argument("--javac", default=program_default("CAMEL_JAVAC", "javac"))
    parser.add_argument("--jar", type=Path, default=DEFAULT_JAR)
    parser.add_argument("--data-dir", type=Path, default=DEFAULT_DATA_DIR)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--log", type=Path)
    return parser.parse_args()


def main() -> None:
    args = parse_args()
    output = args.output.expanduser().resolve()
    log = args.log.expanduser().resolve() if args.log else output.with_name(output.name + ".log")
    output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix=".dial-camel-", dir=output.parent) as name:
        temp_dir = Path(name)
        classes_dir = temp_dir / "classes"
        classes_dir.mkdir()
        jar = args.jar.expanduser().resolve()
        compiled = subprocess.run(
            [str(args.javac), "-encoding", "UTF-8", "-cp", str(jar), "-d", str(classes_dir), str(BRIDGE_SOURCE)],
            cwd=PROJECT_ROOT,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )
        log_text = compiled.stdout
        if compiled.returncode != 0:
            log.write_text(log_text, encoding="utf-8")
            raise RuntimeError(f"Camel bridge compilation failed; see {log}")

        temp_output = temp_dir / "camel_result.tsv"
        classpath = os.pathsep.join((str(classes_dir), str(jar)))
        completed = subprocess.run(
            [str(args.java), "-cp", classpath, "CamelBridge", str(args.data_dir.expanduser().resolve()), str(temp_output)],
            cwd=PROJECT_ROOT,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )
        log_text += completed.stdout
        log.write_text(log_text, encoding="utf-8")
        if completed.returncode != 0:
            raise RuntimeError(f"Camel exited with status {completed.returncode}; see {log}")
        temp_output.replace(output)

    print(f"Camel result: {output} (log={log})")


if __name__ == "__main__":
    main()
