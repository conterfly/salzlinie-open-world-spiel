#!/usr/bin/env python3
"""Leistungsgrenze: vergleicht Dateien des CSV Profilers mit den Budgets aus DA_PerfBudgets.

Aufruf: python Tools/PerfGate.py <Ordner> [--graphics]

Der Ordner enthält Budgets.csv und je Messlauf eine Datei Lauf*.csv. Beides schreibt der Test SL.Core.008.PerfRepeat.
Exitcode 0: alles im Budget. 1: eine Kategorie liegt mehr als 10 % darüber. 2: Dateien fehlen oder sind unlesbar.
"""

import argparse
import csv
import os
import sys
from pathlib import Path

# Spalten des CSV Profilers je Kategorie aus Master 5. SLBudget/... sind unsere eigenen Systeme, Exclusive/... die der Engine.
# Eigene Zeit innerhalb von CharacterMovement zählt doppelt. Der Wert ist dort leicht zu hoch, nie zu niedrig.
CPU_COLUMNS = {
    "KI": ["SLBudget/Ai", "Exclusive/GameThread/NavigationBuild"],
    "Physik": ["SLBudget/Physics", "Exclusive/GameThread/Physics"],
    "Animation": ["SLBudget/Animation", "Exclusive/GameThread/Animation"],
    "Gameplay": ["SLBudget/Gameplay", "Exclusive/GameThread/CharacterMovement"],
    "Streaming": ["SLBudget/Streaming", "Exclusive/GameThread/AsyncLoading"],
    "UI und Audio": ["SLBudget/UiAudio", "Exclusive/GameThread/UI"],
}

# Jede GPU-Spalte gehört zur ersten Kategorie, von der ein Wort im Namen vorkommt. [PRÜFEN: Spaltennamen in 5.9]
GPU_WORDS = [
    ("Haare", ["Hair"]),
    ("Lumen", ["Lumen", "DiffuseIndirect"]),
    ("Schatten", ["Shadow"]),
    ("Volumetrik", ["Volumetric", "SkyAtmosphere", "Fog", "Cloud"]),
    ("Post und TSR", ["PostProcess", "TemporalSuperResolution", "TSR", "Bloom", "MotionBlur", "DepthOfField", "Tonemap"]),
    ("Materialien", ["BasePass", "MaterialCache", "Shading"]),
    ("Geometrie", ["Nanite", "PrePass", "HZB", "GPUScene", "InstanceCulling"]),
]


class GateError(Exception):
    """Fehlende oder unlesbare Datei."""


def to_number(text):
    try:
        return float(text.replace(",", "."))
    except ValueError:
        return 0.0


def read_budgets(folder):
    """Liefert {(Bereich, Kategorie): Grenze}."""
    file = folder / "Budgets.csv"
    if not file.is_file():
        raise GateError(f"{file} fehlt")
    with file.open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.reader(stream, delimiter=";"))
    budgets = {(row[0], row[1]): to_number(row[2]) for row in rows[1:] if len(row) >= 3}
    for key in [("Bild", "Mittel"), ("Bild", "Perzentil99"), ("Toleranz", "Prozent")]:
        if key not in budgets:
            raise GateError(f"{file}: Zeile {';'.join(key)} fehlt")
    return budgets


def read_profile(file):
    """Liefert {Spalte: [Wert je Bild]}. Die vollständige Kopfzeile steht am Ende, frühe Zeilen sind kürzer."""
    with file.open(encoding="utf-8-sig", newline="", errors="replace") as stream:
        rows = [row for row in csv.reader(stream) if row]
    headers = [index for index, row in enumerate(rows) if row[0] == "EVENTS"]
    if not headers:
        raise GateError(f"{file} ist keine Datei des CSV Profilers")
    names = rows[headers[-1]]
    frames = [row for index, row in enumerate(rows[: headers[-1]]) if index not in headers]
    if not frames:
        raise GateError(f"{file} enthält kein Bild")
    return {name: [to_number(row[i]) if i < len(row) else 0.0 for row in frames] for i, name in enumerate(names) if i > 0}


def mean(values):
    return sum(values) / len(values)


def percentile99(values):
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(len(ordered) * 0.99))]


def gpu_category(column):
    name = column[len("GPU/"):].lower()
    for category, words in GPU_WORDS:
        if any(word.lower() in name for word in words):
            return category
    return None


def measure(profile):
    """Mittelwerte eines Laufs als {(Bereich, Kategorie): ms}. Nicht gemessene Kategorien fehlen."""
    if "FrameTime" not in profile:
        raise GateError("Spalte FrameTime fehlt")
    values = {("Bild", "Mittel"): mean(profile["FrameTime"]), ("Bild", "Perzentil99"): percentile99(profile["FrameTime"])}
    for category, columns in CPU_COLUMNS.items():
        found = [mean(profile[column]) for column in columns if column in profile]
        if found:
            values[("CPU", category)] = sum(found)
    for column, frames in profile.items():
        if column.startswith("GPU/") and column != "GPU/Total":
            category = gpu_category(column) or "Rest"
            values[("GPU", category)] = values.get(("GPU", category), 0.0) + mean(frames)
    return values


def judge(budgets, runs, graphics):
    """Liefert je Budget (Bereich, Kategorie, Mittel, Grenze, Ergebnis)."""
    tolerance = 1.0 + budgets[("Toleranz", "Prozent")] / 100.0
    rows = []
    for (area, category), budget in budgets.items():
        if area == "Toleranz":
            continue
        measured = [run[(area, category)] for run in runs if (area, category) in run]
        # Für die Bildzeit gilt Master 5 ohne Aufschlag, für Kategorien 10 %.
        limit = budget if area == "Bild" else budget * tolerance
        if measured:
            rows.append((area, category, mean(measured), limit, "ok" if mean(measured) <= limit else "ROT"))
        else:
            # In diesem Lauf arbeitete kein System dieser Kategorie.
            rows.append((area, category, None, limit, "nicht gemessen"))
    if graphics and not any(area == "GPU" for run in runs for area, _ in run):
        rows.append(("GPU", "alle Spalten", None, None, "ROT"))
    rest = [run[("GPU", "Rest")] for run in runs if ("GPU", "Rest") in run]
    if rest:
        rows.append(("GPU", "ohne Kategorie", mean(rest), None, "Hinweis"))
    return rows


def format_ms(value):
    return "–" if value is None else f"{value:.2f}".replace(".", ",")


def write_result(folder, rows):
    with (folder / "Leistung.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream, delimiter=";", lineterminator="\n")
        writer.writerow(["Bereich", "Kategorie", "Gemessen ms", "Erlaubt ms", "Ergebnis"])
        for area, category, value, limit, result in rows:
            writer.writerow([area, category, format_ms(value), format_ms(limit), result])


def write_summary(rows):
    """Tabelle auf der Übersichtsseite von GitHub Actions."""
    file = os.environ.get("GITHUB_STEP_SUMMARY")
    if not file:
        return
    with open(file, "a", encoding="utf-8") as stream:
        stream.write("\n### Leistung\n\nBereich | Kategorie | gemessen ms | erlaubt ms | Ergebnis\n--- | --- | --- | --- | ---\n")
        for area, category, value, limit, result in rows:
            stream.write(f"{area} | {category} | {format_ms(value)} | {format_ms(limit)} | {result}\n")


def main():
    # Umgeleitete Ausgaben sind unter Windows sonst nicht UTF-8.
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description="Vergleicht Messläufe mit den Budgets aus Master 5.")
    parser.add_argument("folder", type=Path, help="Ordner mit Budgets.csv und Lauf*.csv")
    parser.add_argument("--graphics", action="store_true", help="Ein Lauf ganz ohne GPU-Zeiten ist ein Fehler")
    arguments = parser.parse_args()
    try:
        budgets = read_budgets(arguments.folder)
        files = sorted(arguments.folder.glob("Lauf*.csv"))
        if not files:
            raise GateError(f"Keine Messläufe in {arguments.folder}")
        rows = judge(budgets, [measure(read_profile(file)) for file in files], arguments.graphics)
        write_result(arguments.folder, rows)
    except (GateError, OSError) as problem:
        print(f"FEHLER: {problem}")
        return 2

    for area, category, value, limit, result in rows:
        print(f"{result:<15} {area:<5} {category:<16} {format_ms(value):>8} ms, erlaubt {format_ms(limit)} ms")
    write_summary(rows)
    red = [f"{area} {category}" for area, category, _, _, result in rows if result == "ROT"]
    print(f"LEISTUNG ROT: {', '.join(red)}" if red else f"LEISTUNG GRÜN, {len(files)} Läufe")
    return 1 if red else 0


if __name__ == "__main__":
    sys.exit(main())
