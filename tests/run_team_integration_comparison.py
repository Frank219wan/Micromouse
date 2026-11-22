#!/usr/bin/env python3
"""Paired virtual MMS runs from immutable baseline executables and integration."""
import argparse
import csv
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--integrated", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    output = root / "docs/data/team-integration"
    output.mkdir(parents=True, exist_ok=True)
    binaries = {
        "original": args.baseline.resolve() / "experiment_original",
        "current-dynamic": args.baseline.resolve() / "experiment_dynamic",
        "integrated-dynamic": args.integrated.resolve() / "experiment_dynamic",
    }
    cases = {
        "prior-93001": ["--seed-range", "93001", "25", "4096"],
        "fresh-94001": ["--seed-range", "94001", "25", "4096"],
        "structured": ["--suite", "known", "4096"],
    }
    for dataset, command in cases.items():
        for name, exe in binaries.items():
            if not exe.is_file():
                raise FileNotFoundError(exe)
            result = subprocess.run(
                [str(exe), *command, str(root / "tests/mazes")],
                check=True, capture_output=True, text=True)
            rows = list(csv.DictReader(result.stdout.splitlines()))
            expected = 55 if dataset == "structured" else 375
            if len(rows) != expected:
                raise RuntimeError(f"{dataset}/{name}: {len(rows)} != {expected}")
            path = output / f"{dataset}-{name}.csv"
            path.write_text(result.stdout)
            print(dataset, name, len(rows),
                  "complete", sum(int(row["complete"]) for row in rows),
                  "file", path, flush=True)


if __name__ == "__main__":
    main()
