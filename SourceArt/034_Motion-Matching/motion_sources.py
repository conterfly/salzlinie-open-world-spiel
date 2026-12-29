"""Liest Aufnahmen von CMU (BVH) und aus 100STYLE und legt sie auf das Standardskelett.

Ergebnis sind immer Becken in cm und Drehungen gegenueber der T-Haltung [n, 22, 4] mit 30 Bildern je Sekunde.
"""
import gzip
import json

from motion_rig import *

CMU_BONES = {
    "Pelvis": "Hips", "Spine1": "LowerBack", "Spine2": "Spine", "Spine3": "Spine1", "Neck": "Neck", "Head": "Head",
    "ClavicleL": "LeftShoulder", "UpperArmL": "LeftArm", "LowerArmL": "LeftForeArm", "HandL": "LeftHand",
    "ClavicleR": "RightShoulder", "UpperArmR": "RightArm", "LowerArmR": "RightForeArm", "HandR": "RightHand",
    "ThighL": "LeftUpLeg", "CalfL": "LeftLeg", "FootL": "LeftFoot", "BallL": "LeftToeBase",
    "ThighR": "RightUpLeg", "CalfR": "RightLeg", "FootR": "RightFoot", "BallR": "RightToeBase"}

STYLE_BONES = {"Pelvis": "Hips", "Spine1": "Spine", "Spine2": "Chest", "Spine3": "UpperChest", "Neck": "Neck", "Head": "Head"}
for short, long in (("L", "Left"), ("R", "Right")):
    STYLE_BONES.update({
        "Clavicle" + short: long + "Shoulder", "UpperArm" + short: long + "UpperArm", "LowerArm" + short: long + "LowerArm",
        "Hand" + short: long + "Hand", "Thigh" + short: long + "UpperLeg", "Calf" + short: long + "LowerLeg",
        "Foot" + short: long + "Foot", "Ball" + short: long + "Toes"})

# Knochen, deren Richtung in der T-Haltung stimmen muss
CHILD = {"UpperArmL": "LowerArmL", "LowerArmL": "HandL", "UpperArmR": "LowerArmR", "LowerArmR": "HandR",
         "ThighL": "CalfL", "CalfL": "FootL", "ThighR": "CalfR", "CalfR": "FootR"}

# Eine Einheit der CMU-Dateien in cm
CMU_UNIT_CM = 2.54 / 0.45

UP = np.array([0, 0, 1.0])


def to_vector(v):
    """Quelle: X links, Y oben, Z vorn. Ziel: X vorn, Y rechts, Z oben. Die Haendigkeit wechselt."""
    return np.stack([v[..., 2], -v[..., 0], v[..., 1]], -1)


def to_quat(q):
    return np.stack([-q[..., 2], q[..., 0], -q[..., 1], q[..., 3]], -1)


def read_bvh(path):
    text = open(path, errors="replace").read()
    head, motion = text.split("MOTION")
    names, parents, offsets, stack, channels = [], [], [], [], []
    for line in head.splitlines():
        words = line.split()
        if not words:
            continue
        if words[0] in ("ROOT", "JOINT"):
            parents.append(stack[-1] if stack else -1)
            names.append(words[1])
            stack.append(len(names) - 1)
            offsets.append(None)
            channels.append(None)
        elif words[0] == "End":
            stack.append(-9)
        elif words[0] == "OFFSET" and stack and stack[-1] >= 0:
            offsets[stack[-1]] = [float(x) for x in words[1:4]]
        elif words[0] == "CHANNELS":
            channels[stack[-1]] = words[2:]
        elif words[0] == "}":
            stack.pop()
    lines = motion.strip().splitlines()
    count, step_sec = int(lines[0].split()[1]), float(lines[1].split()[2])
    data = np.array(" ".join(lines[2:]).split(), float).reshape(count, -1)
    return names, parents, np.array(offsets), channels, data, step_sec


def load_cmu(path):
    names, parents, offsets, channels, data, step_sec = read_bvh(path)
    n = len(data)
    G = np.zeros((n, len(names), 4))
    P = np.zeros((n, len(names), 3))
    column = 0
    for j, joint_channels in enumerate(channels):
        q = np.tile([0, 0, 0, 1.0], (n, 1))
        t = np.tile(offsets[j], (n, 1))
        for name in joint_channels:
            v = data[:, column]
            column += 1
            axis = "XYZ".index(name[0])
            if name.endswith("position"):
                t[:, axis] = v
            else:
                q = qmul(q, qaxis(np.eye(3)[axis], np.radians(v)))
        if parents[j] < 0:
            G[:, j] = q
            P[:, j] = t
        else:
            G[:, j] = qmul(G[:, parents[j]], q)
            P[:, j] = P[:, parents[j]] + qrot(G[:, parents[j]], t)
    index = [names.index(CMU_BONES[joint]) for joint in JOINTS]
    G = to_quat(G[:, index])
    P = to_vector(P[:, index]) * CMU_UNIT_CM

    # Das erste Bild ist die T-Haltung. Kleine Abweichungen der Richtung gleicht eine Drehung aus.
    D = qmul(G, qinv(G[0:1].copy()))
    for joint, child in CHILD.items():
        a, b = IDX[joint], IDX[child]
        D[:, a] = qmul(D[:, a], qbetween(OFFSET[b][None], (P[0, b] - P[0, a])[None]))
    leg = np.linalg.norm(P[0, IDX["ThighL"]] - P[0, IDX["CalfL"]]) + np.linalg.norm(P[0, IDX["CalfL"]] - P[0, IDX["FootL"]])
    hips = (P[:, IDX["ThighL"]] + P[:, IDX["ThighR"]]) / 2
    pelvis = hips * (LEG / leg) - qrot(D[:, 0], np.array([0, 0, -5.0]))
    step = int(round(1 / 30 / step_sec))
    D, pelvis = qcont(D[1:]), pelvis[1:]
    sigma = step / 2.5
    return smooth(pelvis, sigma)[::step], qnorm(smooth(D, sigma))[::step]


def load_style(path):
    """Eine Datei aus 100STYLE als JSON mit Drehungen je Knochen und 60 Bildern je Sekunde."""
    frames = json.load(gzip.open(path))["frames"]
    local = {bone: np.array([f["q"][bone] for f in frames], float) for bone in set(STYLE_BONES.values())}
    G = np.zeros((len(frames), 22, 4))
    for j, joint in enumerate(JOINTS):
        q = qnorm(local[STYLE_BONES[joint]])
        G[:, j] = q if PARENT[j] < 0 else qmul(G[:, PARENT[j]], q)
    planted = np.array([[f["contactos"]["L"], f["contactos"]["R"]] for f in frames])
    return to_vector(np.array([f["hips"] for f in frames], float)) * 100, to_quat(G), planted


def yaw_of(v):
    return np.arctan2(v[..., 1], v[..., 0])


def mean_quat(q):
    w, v = np.linalg.eigh(np.einsum("ni,nj->ij", q, q))
    return v[:, -1]


class StyleRig:
    """Masse und T-Haltung des Skeletts, auf dem die Clips aus 100STYLE liegen. Beides steht nicht in den Dateien,
    folgt aber daraus, dass stehende Fuesse am Platz bleiben."""

    # Achsen der Quelle nach dem Wechsel: X -> -Y, Y -> Z, Z -> X
    X, Y, Z = to_vector(np.eye(3)[0]), to_vector(np.eye(3)[1]), to_vector(np.eye(3)[2])

    def rest_from(self, y, z):
        """Drehung, die die Quellachse Y nach y und Z nach z bringt."""
        y = np.asarray(y, float)
        z = np.asarray(z, float)
        z = z - y * (z @ y) / (y @ y)
        y = y / np.linalg.norm(y)
        z = z / np.linalg.norm(z)
        source = np.stack([self.X, self.Y, self.Z], -1)
        target = np.stack([-np.cross(y, z), y, z], -1)
        return mat2q(target @ source.T)

    def __init__(self, clips):
        rows, rhs = [], []
        feet = {s: [] for s in "LR"}
        toes = {s: [] for s in "LR"}
        for hips, G, planted in clips:
            for i, s in enumerate("LR"):
                on = planted[:, i] > 0
                m = np.nonzero(on[:-3] & on[3:])[0]
                columns = [qrot(G[:, 0], a) for a in (self.X * (1 if s == "L" else -1), self.Y, self.Z)]
                columns += [qrot(G[:, IDX["Thigh" + s]], self.Y), qrot(G[:, IDX["Calf" + s]], self.Y)]
                A = np.stack(columns, -1)
                rows.append((A[m + 3] - A[m]).reshape(-1, 5))
                rhs.append(-(hips[m + 3] - hips[m]).reshape(-1))
                on = np.nonzero(on)[0]
                for name, store in (("Foot", feet), ("Ball", toes)):
                    g = G[on, IDX[name + s]]
                    store[s].append(qmul(qaxis(UP, -yaw_of(qrot(g, self.Y))), g))
        _, self.hip_y, self.hip_z, thigh, calf = np.linalg.lstsq(np.concatenate(rows), np.concatenate(rhs), rcond=None)[0]
        self.scale = LEG / (thigh + calf)

        R = np.tile([0, 0, 0, 1.0], (22, 1))
        forward = np.array([1.0, 0, 0])
        for s, side in (("L", -1.0), ("R", 1.0)):
            out = np.array([0, side, 0])
            for name in ("Thigh", "Calf"):
                R[IDX[name + s]] = self.rest_from(-UP, -forward)
            R[IDX["Clavicle" + s]] = self.rest_from(out, UP)
            # Achse, um die sich der Ellenbogen beugt
            bends = []
            for hips, G, planted in clips:
                q = qmul(qinv(G[:, IDX["UpperArm" + s]]), G[:, IDX["LowerArm" + s]])
                bends.append((q * np.sign(q[:, 3:]))[:, :3])
            bends = np.concatenate(bends)
            axis = bends[np.linalg.norm(bends, axis=1) > 0.15].sum(0)
            axis -= self.Y * (axis @ self.Y)
            axis /= np.linalg.norm(axis)
            want = np.cross(out, forward)
            source = np.stack([self.Y, axis, np.cross(self.Y, axis)], -1)
            target = np.stack([out, want, np.cross(out, want)], -1)
            for name in ("UpperArm", "LowerArm", "Hand"):
                R[IDX[name + s]] = mat2q(target @ source.T)
            R[IDX["Foot" + s]] = mean_quat(np.concatenate(feet[s]))
            R[IDX["Ball" + s]] = mean_quat(np.concatenate(toes[s]))
        self.rest = R

    def convert(self, clip):
        hips, G, planted = clip
        D = qmul(G, qinv(self.rest))
        joint = hips + qrot(G[:, 0], self.Y * self.hip_y + self.Z * self.hip_z)
        pelvis = joint * self.scale - qrot(D[:, 0], np.array([0, 0, -5.0]))
        return smooth(pelvis, .8)[::2], qnorm(smooth(qcont(D), .8))[::2]
