#!/usr/bin/env python3
"""Wertet Testläufe aus und schreibt junit.xml und Bericht.html.

Aufruf: python Tools/TestReport.py <Berichtsordner> [<weitere Ordner>] [--log Datei] [--status Docs/STATUS.md] [--complete]
        python Tools/TestReport.py --repeats Wiederholungen.csv --out <Ordner>

Jeder Berichtsordner enthält index.json aus -ReportExportPath. Fehlt sie nach einem Absturz, zählt das Log.
Ohne --out landen beide Berichte im ersten Ordner. Exitcode 0: grün. 1: rot. 2: Dateien fehlen oder sind unlesbar.
"""

import argparse
import csv
import html
import json
import os
import re
import sys
import xml.etree.ElementTree as ElementTree
from dataclasses import dataclass, field
from pathlib import Path

GOOD_STATES = {"Success", "Passed"}

# So nennt die Engine Funktionstests in Karten: Project.Functional Tests.SL.Core.<Ordner>.L_Test_<Nr>.<Actor>
FUNCTIONAL_PREFIX = "Project.Functional Tests."

MAX_QUARANTINE = 5
QUARANTINE_FILE = Path(__file__).resolve().parent / "CI" / "Quarantine.csv"


class ReportError(Exception):
    """Fehlende oder unlesbare Datei."""


@dataclass
class TestResult:
    name: str
    good: bool
    seconds: float = 0.0
    map_name: str = ""
    messages: list = field(default_factory=list)
    infos: list = field(default_factory=list)
    quarantined: bool = False

    @property
    def label(self):
        if self.good:
            return "GRÜN"
        return "WACKELT" if self.quarantined else "ROT"


def shorten(path):
    return path[len(FUNCTIONAL_PREFIX):] if path.startswith(FUNCTIONAL_PREFIX) else path


def map_from_path(name):
    """Kartenname aus dem Pfad eines Funktionstests, sonst leer."""
    parts = [part for part in name.split(".") if part.startswith("L_")]
    return parts[-1] if parts else ""


def read_index(file):
    try:
        report = json.loads(file.read_text(encoding="utf-8-sig"))
    except (OSError, ValueError) as problem:
        raise ReportError(f"{file} ist unlesbar: {problem}") from problem
    results = []
    for test in report.get("tests", []):
        name = shorten(test.get("fullTestPath", ""))
        result = TestResult(name, test.get("state") in GOOD_STATES, float(test.get("duration", 0.0)), map_from_path(name))
        for entry in test.get("entries", []):
            event = entry.get("event", {})
            message = event.get("message", "")
            if event.get("type") == "Error":
                result.messages.append(message)
            elif message.startswith("Karte: "):
                # Schreibt FSLTestConditions am Ende jedes Tests.
                result.map_name = result.map_name or message[len("Karte: "):]
            else:
                result.infos.append(message)
        results.append(result)
    return results


def read_log(file):
    """Ergebnisse aus dem Editor-Log. Ein begonnener Test ohne Ende gilt als Absturz."""
    results = {}
    try:
        text = file.read_text(encoding="utf-8-sig", errors="replace")
    except OSError as problem:
        raise ReportError(f"{file} ist unlesbar: {problem}") from problem
    for line in text.splitlines():
        started = re.search(r"Test Started\. Name=\{[^}]*\} Path=\{([^}]+)\}", line)
        done = re.search(r"Test Completed\. Result=\{([^}]+)\}.*Path=\{([^}]+)\}", line)
        if started:
            name = shorten(started.group(1))
            results[name] = TestResult(name, False, 0.0, map_from_path(name), ["Der Editor endete während dieses Tests"])
        elif done:
            name = shorten(done.group(2))
            results[name] = TestResult(name, done.group(1) in GOOD_STATES, 0.0, map_from_path(name))
    return list(results.values())


def read_rows(file):
    """Zeilen einer CSV-Datei des Projekts ohne die Kopfzeile."""
    try:
        with file.open(encoding="utf-8-sig", newline="") as stream:
            return [row for row in csv.reader(stream, delimiter=";") if row][1:]
    except OSError as problem:
        raise ReportError(f"{file} ist unlesbar: {problem}") from problem


def read_quarantine(file):
    """Tests, die rot sein dürfen, bis die Ursache behoben ist."""
    rows = read_rows(file)
    if len(rows) > MAX_QUARANTINE:
        raise ReportError(f"{file} hat {len(rows)} Einträge, erlaubt sind {MAX_QUARANTINE}. Erst Ursachen beheben")
    for row in rows:
        if len(row) < 3 or not all(cell.strip() for cell in row[:3]):
            raise ReportError(f"{file}: Test, Datum und Grund sind Pflicht: {';'.join(row)}")
    return {row[0].strip() for row in rows}


def read_expected(status_file):
    """Liefert {Modulnummer: Anzahl Tests} für jedes gebaute Modul aus Docs/STATUS.md."""
    try:
        text = status_file.read_text(encoding="utf-8")
    except OSError as problem:
        raise ReportError(f"{status_file} ist unlesbar: {problem}") from problem
    rows = re.findall(r"^(\d{3}) \| ([^|]+) \| \d+/(\d+) \|", text, re.MULTILINE)
    # Von einem Modul „in Arbeit“ dürfen Tests noch fehlen.
    return {number: int(count) for number, state, count in rows if state.strip() not in ("offen", "in Arbeit")}


def find_missing(results, expected, complete):
    """Ein gelöschter Test soll auffallen. Ohne complete genügt ein Test je Modul, denn Grafiktests laufen nur nachts."""
    counts = {}
    for name in {result.name for result in results}:
        number = re.match(r"SL\.\w+\.(\d{3})", name)
        if number:
            counts[number.group(1)] = counts.get(number.group(1), 0) + 1
    problems = []
    for number, count in sorted(expected.items()):
        found = counts.get(number, 0)
        if found < (count if complete else 1):
            problems.append(f"Modul {number}: {found} von {count} Tests gelaufen")
    return problems


def merge(results):
    """Läuft ein Test in mehreren Läufen, zählt er einmal, und zwar rot, sobald er einmal rot war."""
    merged = {}
    for result in results:
        old = merged.get(result.name)
        if old is None or (old.good and not result.good):
            merged[result.name] = result
    return sorted(merged.values(), key=lambda result: result.name)


def write_junit(file, results, problems):
    suites = ElementTree.Element("testsuites", name="Salzlinie")
    suite = ElementTree.SubElement(
        suites, "testsuite", name="Salzlinie", tests=str(len(results) + len(problems)),
        failures=str(sum(1 for result in results if result.label == "ROT") + len(problems)),
        skipped=str(sum(1 for result in results if result.label == "WACKELT")),
        time=f"{sum(result.seconds for result in results):.3f}")
    for result in results:
        group, _, short = result.name.rpartition(".")
        case = ElementTree.SubElement(suite, "testcase", classname=group, name=short, time=f"{result.seconds:.3f}")
        if result.map_name:
            properties = ElementTree.SubElement(case, "properties")
            ElementTree.SubElement(properties, "property", name="Karte", value=result.map_name)
        text = "\n".join(result.messages) or "Keine Meldung"
        if result.label == "ROT":
            ElementTree.SubElement(case, "failure", message=result.messages[0] if result.messages else text).text = text
        elif result.label == "WACKELT":
            ElementTree.SubElement(case, "skipped", message=f"Quarantäne: {text}")
    for problem in problems:
        case = ElementTree.SubElement(suite, "testcase", classname="Prüfkette", name=problem.split(":")[0], time="0")
        ElementTree.SubElement(case, "failure", message=problem).text = problem
    ElementTree.indent(suites)
    ElementTree.ElementTree(suites).write(file, encoding="utf-8", xml_declaration=True)


PAGE = """<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8"><title>Salzlinie: Testbericht</title>
<style>
body {{ font: 15px/1.5 system-ui, sans-serif; margin: 2rem auto; max-width: 70rem; padding: 0 1rem; color: #1c1c1c; background: #fff; }}
table {{ border-collapse: collapse; width: 100%; }}
th, td {{ text-align: left; vertical-align: top; padding: .35rem .6rem; border-bottom: 1px solid #ddd; }}
.ROT {{ color: #b00020; font-weight: 600; }} .GRÜN {{ color: #1b6e2d; }} .WACKELT {{ color: #8a5a00; font-weight: 600; }}
.message {{ white-space: pre-wrap; }} details {{ color: #555; }}
@media (prefers-color-scheme: dark) {{
body {{ color: #e8e8e8; background: #181818; }} th, td {{ border-color: #3a3a3a; }} details {{ color: #aaa; }}
.ROT {{ color: #ff8a80; }} .GRÜN {{ color: #81c995; }} .WACKELT {{ color: #ffcc80; }} }}
</style></head><body>
<h1>Testbericht</h1>
<p class="{verdict}">{summary}</p>
{problems}
<table><thead><tr><th>Ergebnis</th><th>Test</th><th>Karte</th><th>Dauer</th><th>Meldungen</th></tr></thead><tbody>
{rows}
</tbody></table></body></html>
"""


def write_html(file, results, problems, summary, red):
    rows = []
    for result in sorted(results, key=lambda result: (result.good, result.name)):
        messages = f'<div class="message">{html.escape(chr(10).join(result.messages))}</div>' if result.messages else ""
        if result.infos:
            messages += f'<details><summary>{len(result.infos)} Messwerte und Hinweise</summary>'
            messages += f'<div class="message">{html.escape(chr(10).join(result.infos))}</div></details>'
        seconds = f"{result.seconds:.2f}".replace(".", ",")
        rows.append(f'<tr><td class="{result.label}">{result.label}</td><td>{html.escape(result.name)}</td>'
                    f"<td>{html.escape(result.map_name)}</td><td>{seconds} s</td><td>{messages}</td></tr>")
    listed = "".join(f'<p class="ROT">{html.escape(problem)}</p>' for problem in problems)
    file.write_text(PAGE.format(verdict="ROT" if red else "GRÜN", summary=html.escape(summary), problems=listed, rows="\n".join(rows)), encoding="utf-8")


def write_summary(summary, results, problems):
    """Übersichtsseite von GitHub Actions."""
    file = os.environ.get("GITHUB_STEP_SUMMARY")
    if not file:
        return
    with open(file, "a", encoding="utf-8") as stream:
        stream.write(f"\n### {summary}\n\n")
        for problem in problems:
            stream.write(f"- {problem}\n")
        for result in results:
            if not result.good:
                stream.write(f"- {result.label} `{result.name}`: {result.messages[0] if result.messages else 'keine Meldung'}\n")


def check_repeats(file, quarantine):
    """Zeilen aus sl.Test.Repeat: Test;Laeufe;Fehler;Urteil;Meldung."""
    problems = []
    for row in read_rows(file):
        name, runs, failures, verdict = row[:4]
        if verdict != "stabil" and name not in quarantine:
            problems.append(f"{name}: {verdict}, {failures} von {runs} Läufen rot. {row[4] if len(row) > 4 else ''}".rstrip())
    return problems


def main():
    # Umgeleitete Ausgaben sind unter Windows sonst nicht UTF-8.
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description="Schreibt JUnit-XML und HTML aus Testläufen.")
    parser.add_argument("folders", type=Path, nargs="*", help="Ordner mit index.json")
    parser.add_argument("--out", type=Path, help="Zielordner der Berichte, Standard ist der erste Ordner")
    parser.add_argument("--log", type=Path, help="Editor-Log, falls index.json nach einem Absturz fehlt")
    parser.add_argument("--repeats", type=Path, help="Ergebnis von sl.Test.Repeat")
    parser.add_argument("--status", type=Path, help="STATUS.md, um fehlende Tests zu finden")
    parser.add_argument("--complete", action="store_true", help="Alle Tests aus STATUS.md müssen gelaufen sein")
    parser.add_argument("--exitcode", type=int, default=0, help="Exitcode des Editors, um Abstürze zu erkennen")
    parser.add_argument("--quarantine", type=Path, default=QUARANTINE_FILE)
    arguments = parser.parse_args()
    if not arguments.folders and not (arguments.repeats and arguments.out):
        parser.error("Berichtsordner fehlt")
    out = arguments.out or arguments.folders[0]
    try:
        quarantine = read_quarantine(arguments.quarantine)
        results = []
        for folder in arguments.folders:
            index = folder / "index.json"
            if index.is_file():
                results += read_index(index)
            elif arguments.log:
                print(f"index.json fehlt, Ergebnisse kommen aus {arguments.log}")
                results += read_log(arguments.log)
            else:
                raise ReportError(f"{index} fehlt")
        foreign = [result for result in results if not result.name.startswith("SL.")]
        results = merge(result for result in results if result.name.startswith("SL."))
        for result in results:
            result.quarantined = result.name in quarantine
        problems = ["Kein Test ist gelaufen"] if arguments.folders and not results else []
        if arguments.status:
            problems += find_missing(results, read_expected(arguments.status), arguments.complete)
        if arguments.repeats:
            problems += check_repeats(arguments.repeats, quarantine)

        # Rote Tests setzen den Exitcode ebenfalls, auch die der Engine. Ohne sie deutet er auf einen Absturz hin.
        if arguments.exitcode != 0 and not foreign and all(result.good for result in results):
            problems.append(f"Editor endete mit Exitcode {arguments.exitcode}")

        good_count = sum(1 for result in results if result.good)
        red_count = sum(1 for result in results if result.label == "ROT")
        red = red_count > 0 or bool(problems)
        summary = f"Tests bestanden: {good_count}/{len(results)}"
        if not arguments.folders:
            summary = f"Wiederholt: {len(read_rows(arguments.repeats))} Tests, {len(problems)} auffällig"
        out.mkdir(parents=True, exist_ok=True)
        write_junit(out / "junit.xml", results, problems)
        write_html(out / "Bericht.html", results, problems, summary, red)
    except (ReportError, OSError) as problem:
        print(f"FEHLER: {problem}")
        return 2

    for result in results:
        print(f"{result.label:<8} {result.name}")
        for message in result.messages:
            print(f"         {message}")
    if foreign:
        print(f"{len(foreign)} Engine-Tests liefen mit und zählen nicht.")
    for problem in problems:
        print(f"ROT      {problem}")
    write_summary(summary, results, problems)
    print(summary)
    print(f"Bericht: {out / 'Bericht.html'}")
    return 1 if red else 0


if __name__ == "__main__":
    sys.exit(main())
