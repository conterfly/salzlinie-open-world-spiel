"""Standardskelett und Rechnen mit Drehungen. Achsen wie in Unreal: X vorn, Y rechts, Z oben, cm. Quaternionen x y z w."""
import numpy as np

JOINTS = ["Pelvis", "Spine1", "Spine2", "Spine3", "Neck", "Head",
          "ClavicleL", "UpperArmL", "LowerArmL", "HandL", "ClavicleR", "UpperArmR", "LowerArmR", "HandR",
          "ThighL", "CalfL", "FootL", "BallL", "ThighR", "CalfR", "FootR", "BallR"]
IDX = {n: i for i, n in enumerate(JOINTS)}
PARENT = np.array([-1, 0, 1, 2, 3, 4, 3, 6, 7, 8, 3, 10, 11, 12, 0, 14, 15, 16, 0, 18, 19, 20])
# Lage gegenueber dem Elternteil in der T-Haltung, linke Seite ist -Y
OFFSET = np.array([
    [0, 0, 0], [0, 0, 10], [0.5, 0, 13], [-1, 0, 14], [-1, 0, 17], [2, 0, 11],
    [0, -3, 12], [0, -15, 2], [0, -29, 0], [0, -26, 0],
    [0, 3, 12], [0, 15, 2], [0, 29, 0], [0, 26, 0],
    [0, -9, -5], [0, 0, -43], [0, 0, -42], [14, 0, -6],
    [0, 9, -5], [0, 0, -43], [0, 0, -42], [14, 0, -6]], float)
ANKLE = 8.0
LEG = 85.0
HIP_STAND = 5 + LEG + ANKLE          # Becken im Stand bei gestreckten Beinen


def qmul(a, b):
    ax, ay, az, aw = np.moveaxis(a, -1, 0)
    bx, by, bz, bw = np.moveaxis(b, -1, 0)
    return np.stack([aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
                     aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz], -1)


def qinv(q):
    return q * np.array([-1, -1, -1, 1.0])


def qrot(q, v):
    v = np.broadcast_to(v, np.broadcast_shapes(q[..., :3].shape, np.shape(v)))
    t = 2 * np.cross(q[..., :3], v)
    return v + q[..., 3:] * t + np.cross(q[..., :3], t)


def qnorm(q):
    return q / np.linalg.norm(q, axis=-1, keepdims=True)


def qaxis(axis, ang):
    ang = np.asarray(ang)[..., None] / 2
    return np.concatenate([np.asarray(axis) * np.sin(ang), np.cos(ang)], -1)


def qbetween(a, b):
    a = a / np.linalg.norm(a, axis=-1, keepdims=True)
    b = b / np.linalg.norm(b, axis=-1, keepdims=True)
    return qnorm(np.concatenate([np.cross(a, b), 1 + np.sum(a * b, -1, keepdims=True)], -1) + 1e-12)


def qcont(q):
    """Vorzeichen so, dass aufeinander folgende Bilder zusammenpassen."""
    s = np.sign(np.sum(q[1:] * q[:-1], -1))
    s[s == 0] = 1
    q = q.copy()
    q[1:] *= np.cumprod(s, 0)[..., None]
    return q


def mat2q(m):
    """Stabil fuer alle Faelle, m [..., 3, 3]"""
    t = np.stack([1 + m[..., 0, 0] - m[..., 1, 1] - m[..., 2, 2], 1 - m[..., 0, 0] + m[..., 1, 1] - m[..., 2, 2],
                  1 - m[..., 0, 0] - m[..., 1, 1] + m[..., 2, 2], 1 + m[..., 0, 0] + m[..., 1, 1] + m[..., 2, 2]], -1)
    k = np.argmax(t, -1)
    a, b, c = m[..., 2, 1], m[..., 0, 2], m[..., 1, 0]
    d, e, f = m[..., 1, 2], m[..., 2, 0], m[..., 0, 1]
    cand = np.stack([np.stack([t[..., 0], c + f, b + e, a - d], -1), np.stack([c + f, t[..., 1], a + d, b - e], -1),
                     np.stack([b + e, a + d, t[..., 2], c - f], -1), np.stack([a - d, b - e, c - f, t[..., 3]], -1)], -2)
    return qnorm(np.take_along_axis(cand, k[..., None, None].repeat(4, -1), -2)[..., 0, :])


def fk(pelvis, glob):
    """Orte aller Gelenke aus dem Becken und den Drehungen im Raum [n, 22, 4]"""
    pos = np.zeros(glob.shape[:-1] + (3,))
    pos[:, 0] = pelvis
    for j in range(1, 22):
        pos[:, j] = pos[:, PARENT[j]] + qrot(glob[:, PARENT[j]], OFFSET[j])
    return pos


def smooth(x, sigma):
    """Gauss ueber die Zeit, Raender gespiegelt an ihrem Endwert"""
    if sigma <= 0:
        return x
    r = int(4 * sigma + 1)
    w = np.exp(-0.5 * (np.arange(-r, r + 1) / sigma) ** 2)
    w /= w.sum()
    i = np.arange(-r, len(x) + r)
    m = len(x) - 1
    # Spiegeln an den Enden, damit Tempo und Richtung dort bleiben
    k = np.clip(np.where(i < 0, -i, np.where(i > m, 2 * m - i, i)), 0, m)
    shape = (-1,) + (1,) * (x.ndim - 1)
    after = np.where((i > m).reshape(shape), 2 * x[m] - x[k], x[k])
    p = np.where((i < 0).reshape(shape), 2 * x[0] - x[k], after)
    flat = p.reshape(len(p), -1)
    out = np.stack([np.convolve(flat[:, k], w, "valid") for k in range(flat.shape[1])], -1)
    return out.reshape(x.shape)
