"""Macht aus Aufnahmen von CMU und aus 100STYLE die Dateien Motion.slmotion und SLMotionClips.csv.

Quellen:
- CMU Graphics Lab Motion Capture Database, mocap.cs.cmu.edu. Ueber github.com/una-dinosauria/cmu-mocap als BVH,
  umgewandelt von B. Hahne. Frei nutzbar, auch in Produkten.
- The 100STYLE Dataset, Ian Mason, CC BY 4.0, www.ianxmason.com/100style. Als JSON aus der Veroeffentlichung von
  github.com/fr4j4/pixel-series-mocap, ein Ordner je Stil.

Aufruf: python make_motion.py <Ordner data von cmu-mocap> <Ordner mit den Stilen aus 100STYLE>
Braucht numpy. Danach im Editor alle Assets in SL/Character/034_Motion-Matching loeschen und Tools/CreateAssets.ps1 starten.
"""
import csv
import struct
import sys
from multiprocessing import Pool
from pathlib import Path

from motion_clean import *
from motion_sources import StyleRig, load_cmu, load_style

TARGET = Path(__file__).resolve().parents[2] / "SourceData" / "034_Motion-Matching"

# Person_Aufnahmen aus CMU je Gangart. Die Reihenfolge gilt auch in der Datei.
CMU_TAKES = {
    "Neutral": "07_01-03,06-11 08_01-03,06,08-10 16_08,57,11-34,35-56,58 35_01-16,28-34,17-26 "
               "69_01-09,12-14,16-36,38,39,42,44,46,48,50,59-61 09_01-09,11 104_02,19,22,27 02_03 38_03 78_06-10,12,32 "
               "128_02,03,05-08 131_01,02 133_11-13 134_12-14 141_01-03,34 91_01-04,29,31,34,57,62 127_03-12,15-20 "
               "143_01-04,29,32,38-40,42 82_08,11,13-15 137_28,29 136_20-24",
    "Hurried": "91_17,22 132_17-22 82_12 16_12",
    "Tired": "91_10,13,14,27 82_10 132_45-50",
    "Injured": "77_19,20,22-24 91_16,24",
    "Drunk": "91_09 137_15,16 104_13",
    "Armed": "77_10-13",
    "Careful": "77_25-32 91_18",
}
STYLE_TAKES = {"Neutral": ["Neutral", "StartStop"], "Hurried": ["Rushed"], "Tired": ["Depressed"],
               "Injured": ["LimpLeft", "LimpRight"], "Drunk": ["Drunk"], "Armed": ["Swat"]}
STYLE_PARTS = "FW FR BW BR SW SR TR1 ID".split()

# Dieselbe Person hinkt links und rechts. Gespiegelt hinken alle Aufnahmen auf derselben Seite.
MIRRORED = "LimpLeft"
SWAP = np.array([JOINTS.index(n[:-1] + ("R" if n[-1] == "L" else "L")) if n[-1] in "LR" else i for i, n in enumerate(JOINTS)])

FILE_VERSION = 1
FRAME_TYPE = [("root", "<f4", 3), ("pelvis", "<i2", 3), ("rotation", "<u2", (22, 3)), ("contacts", "u1"), ("labels", "u1")]


def expand(text):
    """Macht aus 07_01-03,06 die Namen 07_01, 07_02, 07_03 und 07_06."""
    names = []
    for group in text.split():
        person, takes = group.split("_")
        for part in takes.split(","):
            if "-" in part:
                first, last = part.split("-")
                names += ["%s_%02d" % (person, i) for i in range(int(first), int(last) + 1)]
            else:
                names.append("%s_%s" % (person, part))
    return names


def mirror(pelvis, D):
    return pelvis * np.array([1, -1, 1]), D[:, SWAP] * np.array([-1, 1, -1, 1])


def loop(pelvis, D):
    """Kurzer, gleichmaessiger Lauf: sucht einen Doppelschritt und haengt ihn vier Sekunden lang aneinander."""
    n = len(pelvis)
    path = smooth(pelvis[:, :2], 5)
    speed = np.linalg.norm(np.gradient(path, axis=0), axis=1) * FPS / 100
    forward = qrot(D[:, 0], np.array([1.0, 0, 0]))
    yaw = smooth(np.unwrap(np.arctan2(forward[:, 1], forward[:, 0])), 6)
    if n > 75 or speed.min() < 2 or np.ptp(yaw) > .35:
        return None
    pos = fk(pelvis, D) - pelvis[:, None] * np.array([1, 1, 0])
    heading = np.arctan2(*(path[-1] - path[0])[::-1])
    back = qaxis(np.array([0, 0, 1.0]), np.array(-heading))
    pos = qrot(np.broadcast_to(back, pos.shape[:-1] + (4,)), pos)
    features = np.concatenate([pos, np.gradient(pos, axis=0) * 4], -1).reshape(n, -1)
    best = None
    for length in range(12, 32):
        for i in range(1, n - length - 1):
            cost = np.sqrt(np.mean((features[i] - features[i + length]) ** 2)) + abs(speed[i + length] - speed[i]) * 1.5
            if best is None or cost < best[0]:
                best = (cost, i, length)
    if best is None or best[0] > 1.6 * max(3.4, speed.mean()):
        return None
    _, i, length = best
    repeats = int(np.ceil(4 * FPS / length))
    P, Q = pelvis[i:i + length].copy(), D[i:i + length].copy()

    # Der Fehler am Ende verteilt sich ueber die ganze Schleife.
    share = np.arange(length) / length
    step = pelvis[i + length] - pelvis[i]
    P[:, 2] -= step[2] * share
    end = D[i + length] * np.sign(np.sum(D[i] * D[i + length], -1, keepdims=True))
    error = qmul(D[i], qinv(end))
    error = error * np.sign(error[:, 3:])
    angle = 2 * np.arccos(np.clip(error[:, 3], -1, 1))
    axis = error[:, :3] / np.maximum(np.linalg.norm(error[:, :3], axis=1, keepdims=True), 1e-9)
    for k in range(length):
        Q[k] = qmul(qaxis(axis, angle * share[k]), Q[k])
    P = np.concatenate([P + np.array([step[0], step[1], 0]) * j for j in range(repeats)])
    return P, qnorm(qcont(np.concatenate([Q] * repeats)))


def trim(pelvis, D):
    """Laengstes Stueck ohne Ausreisser der Messung."""
    jumps = np.abs(np.diff(fk(pelvis, D), n=3, axis=0)).max((1, 2))
    worst = np.zeros(len(pelvis))
    worst[1:-2] = jumps
    worst[2:-1] = np.maximum(worst[2:-1], jumps)
    first, last = max(runs((worst <= 26) & (pelvis[:, 2] >= 25)), key=lambda run: run[1] - run[0])
    return pelvis[first:last], D[first:last]


def make_clips(job):
    """Eine Aufnahme ergibt einen Clip, ein kurzer Lauf dazu eine Schleife."""
    style, name, pelvis, D = job
    # Einfache Genauigkeit wie in den Zwischendateien, mit denen Motion.slmotion entstanden ist.
    pelvis, D = trim(pelvis.astype("f4").astype(float), D.astype("f4").astype(float))
    if len(pelvis) < 20:
        return []
    parts = [(name, pelvis, D)]
    looped = loop(pelvis, D)
    if looped is not None:
        parts.append((name + "_Loop",) + looped)
    clips = []
    for clip_name, clip_pelvis, clip_D in parts:
        clip = make_clip(clip_pelvis, clip_D)
        clip.update(name=clip_name, style=style, labels=labels(clip, style))
        # Auf dem Boden Sitzende und Springende gehoeren nicht zum Laufen.
        if clip["pel"][:, 2].min() >= 60 and clip["pel"][:, 2].max() <= 112:
            clips.append(clip)
        else:
            print("verworfen:", clip_name)
    return clips


def read_cmu(path):
    try:
        return load_cmu(path)
    except (ValueError, IndexError) as problem:
        print("nicht lesbar:", path.name, problem)
        return None


def read_jobs(cmu_folder, style_folder, pool):
    files = {path.stem: path for path in cmu_folder.glob("*/*.bvh")}
    takes = [(style, take) for style, text in CMU_TAKES.items() for take in expand(text) if take in files]
    recordings = pool.map(read_cmu, [files[take] for _, take in takes], 4)
    jobs = [(style, "CMU_" + take) + recording for (style, take), recording in zip(takes, recordings) if recording is not None]
    for style, folders in STYLE_TAKES.items():
        for folder in folders:
            # Alle Aufnahmen eines Ordners stammen vom selben Skelett, zusammen verraten sie dessen Masse.
            paths = sorted((style_folder / folder).glob("*.json.gz"))
            clips = [load_style(path) for path in paths]
            rig = StyleRig(clips)
            for path, clip in zip(paths, clips):
                take = path.name.split(".")[0]
                if take.rsplit("_", 1)[1] in STYLE_PARTS:
                    pelvis, D = rig.convert(clip)
                    if folder == MIRRORED:
                        pelvis, D = mirror(pelvis, D)
                    jobs.append((style, "S100_" + take, pelvis, D))
    return jobs


def pack(q):
    """Drehung in 3 x 15 Bit, dazu 2 Bit fuer die groesste Zahl. Gegenstueck: USLMotionClips::Unpack"""
    k = np.argmax(np.abs(q), -1)
    sign = np.sign(np.take_along_axis(q, k[..., None], -1))
    q = q * np.where(sign == 0, 1, sign)
    rest = np.stack([np.take_along_axis(q, ((k + j) % 4)[..., None], -1)[..., 0] for j in (1, 2, 3)], -1)
    v = np.round((rest / np.sqrt(.5) * .5 + .5) * 32767).clip(0, 32767).astype("<u2")
    v[..., 0] |= ((k & 1) << 15).astype("<u2")
    v[..., 1] |= ((k >> 1) << 15).astype("<u2")
    return v


def write(clips):
    first = 0
    with open(TARGET / "SLMotionClips.csv", "w", encoding="utf-8-sig", newline="") as table, open(TARGET / "Motion.slmotion", "wb") as data:
        writer = csv.writer(table, delimiter=";", lineterminator="\n")
        writer.writerow(["Name", "Style", "FirstFrame", "FrameNum"])
        data.write(struct.pack("<4sIIII", b"SLMO", FILE_VERSION, FPS, len(JOINTS), sum(len(clip["sp"]) for clip in clips)))
        for clip in clips:
            n = len(clip["sp"])
            writer.writerow([clip["name"], clip["style"], first, n])
            first += n
            back = qaxis(np.array([0, 0, 1.0]), -clip["yaw"])
            pelvis = clip["pel"].copy()
            pelvis[:, :2] -= clip["root"]
            local = np.zeros((n, 22, 4))
            local[:, 0] = qmul(back, clip["G"][:, 0])
            for j in range(1, 22):
                local[:, j] = qmul(qinv(clip["G"][:, PARENT[j]]), clip["G"][:, j])
            frames = np.zeros(n, dtype=FRAME_TYPE)
            frames["root"][:, :2] = clip["root"] - clip["root"][0]
            frames["root"][:, 2] = clip["yaw"]
            frames["pelvis"] = np.round(qrot(back, pelvis) * 100)
            frames["rotation"] = pack(qnorm(local))
            frames["contacts"] = clip["con"][:, 0] + 2 * clip["con"][:, 1]
            frames["labels"] = clip["labels"]
            data.write(frames.tobytes())


def main(cmu_folder, style_folder):
    with Pool() as pool:
        clips = sum(pool.map(make_clips, read_jobs(Path(cmu_folder), Path(style_folder), pool), 4), [])
    order = list(CMU_TAKES)
    clips.sort(key=lambda clip: (order.index(clip["style"]), clip["name"]))
    write(clips)
    for style in order:
        minutes = sum(len(clip["sp"]) for clip in clips if clip["style"] == style) / FPS / 60
        print("%-8s %5.1f min" % (style, minutes))
    print("%d Clips" % len(clips))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
