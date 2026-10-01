"""Shared constants for DIAL experiment runners."""

from __future__ import annotations

import json
from pathlib import Path


def _load_datasets(filename: str) -> tuple[str, ...]:
    path = Path(__file__).resolve().parents[1] / "config" / filename
    return tuple(
        json.loads(line.strip().removesuffix(","))
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip()
    )


DATASETS = _load_datasets("overall_datasets.inc")
BATCH_DATASETS = _load_datasets("batch_datasets.inc")


OVERALL_METHODS = (
    "DIAL",
    "Crush",
    "Elf*",
    "ALP",
    "Zstd",
    "Gorilla",
    "Chimp128",
    "Elf",
    "Camel",
    "DeXOR",
)

BATCH_METHODS = (
    "DIAL",
    "Zstd",
    "Gorilla",
    "Chimp128",
    "Elf",
    "Elf*",
    "ALP",
    "Crush",
)

ABLATION_VARIANTS = (
    "DIAL",
    "DIAL-FixedBW",
    "DIAL-FullSearch",
    "DIAL-SampleOnly",
)

WORKBOOK_DATASET_LABELS = {
    "City-temp.csv": "CT",
    "IR-bio-temp.csv": "IR",
    "Wind-Speed.csv": "WS",
    "PM10-dust.csv": "PM10",
    "Stocks-UK.csv": "SUK",
    "Stocks-USA.csv": "SUSA",
    "Stocks-DE.csv": "SDE",
    "Dew-point-temp.csv": "DT",
    "Air-pressure.csv": "AP",
    "Basel-wind.csv": "BW",
    "Basel-temp.csv": "BT",
    "Bitcoin-price.csv": "BP",
    "Bird-migration.csv": "BM",
    "Air-sensor.csv": "AS",
    "Food-price.csv": "FP",
    "electric_vehicle_charging.csv": "VC",
    "Blockchain-tr.csv": "BTR",
    "SSD-bench.csv": "SB",
    "City-lat.csv": "Clat",
    "City-lon.csv": "Clon",
    "POI-lat.csv": "Plat",
    "POI-lon.csv": "Plon",
    "Arade_4.csv": "Arade",
    "CMS_1.csv": "CMS1",
    "CMS_9.csv": "CMS9",
    "CMS_25.csv": "CMS25",
    "GOV_10.csv": "GOV",
    "NYC_29.csv": "NYC",
}

WORKBOOK_METHOD_LABELS = {
    "DIAL": "DIAL",
    "Crush": "Crush",
    "Elf*": "ELF_STAR",
    "ALP": "ALP",
    "Zstd": "ZSTD",
    "Gorilla": "GORILLA",
    "Chimp128": "CHIMP",
    "Elf": "ELF",
    "Camel": "CAMEL*",
    "DeXOR": "DEXOR",
}
