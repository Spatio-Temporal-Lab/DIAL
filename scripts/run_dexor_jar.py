#!/usr/bin/env python3

from __future__ import annotations

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


PROJECT_ROOT = Path(__file__).resolve().parents[1]
BRIDGE_SOURCE = PROJECT_ROOT / "scripts/dexor/DexorBridge.java"
DEFAULT_JAR = PROJECT_ROOT.parent / "OL-TSC-1.0-jar-with-dependencies.jar"
DEFAULT_DATA_DIR = PROJECT_ROOT / "data_set"
DEFAULT_OUTPUT = PROJECT_ROOT / "results/dexor/manual/DeXOR.csv"


def program_default(environment_name: str, program: str) -> str | None:
    return os.environ.get(environment_name) or shutil.which(program)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--java", default=program_default("DEXOR_JAVA", "java"))
    parser.add_argument("--javac", default=program_default("DEXOR_JAVAC", "javac"))
    parser.add_argument("--jar", type=Path, default=DEFAULT_JAR)
    parser.add_argument("--data-dir", type=Path, default=DEFAULT_DATA_DIR)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--log", type=Path)
    return parser.parse_args()


def prepare_input(source_dir: Path, target_dir: Path) -> None:
    target_dir.mkdir()
    for source in sorted(source_dir.glob("*.csv")):
        with source.open(encoding="utf-8") as reader, (target_dir / source.name).open(
            "w", encoding="utf-8", newline="\n"
        ) as writer:
            writer.write("timestamp,value\n")
            for index, line in enumerate(reader):
                value = line.rstrip("\r\n")
                writer.write(f"{index},{value}\n")


def main() -> None:
    args = parse_args()
    output = args.output.expanduser().resolve()
    log = args.log.expanduser().resolve() if args.log else output.with_name(output.name + ".log")
    output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix=".dial-dexor-", dir=output.parent) as name:
        temp_dir = Path(name)
        input_dir = temp_dir / "input"
        storage_dir = temp_dir / "storage"
        result_dir = temp_dir / "results"
        classes_dir = temp_dir / "classes"
        classes_dir.mkdir()
        prepare_input(args.data_dir.expanduser().resolve(), input_dir)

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
            raise RuntimeError(f"DeXOR bridge compilation failed; see {log}")

        classpath = os.pathsep.join((str(classes_dir), str(jar)))
        completed = subprocess.run(
            [str(args.java), "-cp", classpath, "DexorBridge", str(input_dir), str(storage_dir), str(result_dir)],
            cwd=PROJECT_ROOT,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )
        log_text += completed.stdout
        log.write_text(log_text, encoding="utf-8")
        if completed.returncode != 0:
            raise RuntimeError(f"DeXOR exited with status {completed.returncode}; see {log}")
        (result_dir / "DeXOR.csv").replace(output)

    print(f"DeXOR result: {output} (log={log})")


if __name__ == "__main__":
    main()
