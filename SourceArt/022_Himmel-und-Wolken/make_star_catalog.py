"""Macht aus dem Yale Bright Star Catalogue die Tabelle SLStarCatalog.csv.

Quelle: Yale Bright Star Catalogue, 5. Ausgabe (Hoffleit und Warren 1991), als JSON aus
https://github.com/brettonw/YaleBrightStarCatalog (bsc5-short.json, MIT-Lizenz).

Aufruf: python make_star_catalog.py bsc5-short.json
"""

import csv
import json
import re
import sys
from pathlib import Path

# Am freien Horizont steht immer die Haelfte ueber der Erde, also rund 4.500.
STAR_COUNT = 9000
DEFAULT_TEMPERATURE_K = 6000
TARGET = Path(__file__).resolve().parents[2] / "SourceData" / "022_Himmel-und-Wolken" / "SLStarCatalog.csv"


def read_angle(text):
    """Stunden oder Grad mit Minuten und Sekunden, das Vorzeichen gilt fuer alles."""
    whole, minutes, seconds = (float(part) for part in re.findall(r"\d+(?:\.\d+)?", text))
    value = whole + minutes / 60 + seconds / 3600
    return -value if text.strip().startswith("-") else value


def comma(value, digits):
    return f"{value:.{digits}f}".rstrip("0").rstrip(".").replace(".", ",")


def main(source):
    stars = json.loads(Path(source).read_text(encoding="utf-8"))
    stars.sort(key=lambda star: (float(star["V"]), int(star["HR"])))
    with TARGET.open("w", encoding="utf-8-sig", newline="") as file:
        writer = csv.writer(file, delimiter=";", lineterminator="\n")
        writer.writerow(["CatalogNumber", "AscensionDeg", "DeclinationDeg", "Magnitude", "TemperatureK"])
        for star in stars[:STAR_COUNT]:
            writer.writerow([
                star["HR"],
                comma(read_angle(star["RA"]) * 15, 3),
                comma(read_angle(star["Dec"]), 3),
                comma(float(star["V"]), 2),
                star.get("K", DEFAULT_TEMPERATURE_K)])
    print(f"{STAR_COUNT} Sterne in {TARGET}")


if __name__ == "__main__":
    main(sys.argv[1])
