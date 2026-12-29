"""Macht aus einer Aufnahme einen Clip: Boden, Kontakte, feste Fuesse, Wurzel."""
from motion_rig import *

FPS = 30


def two_bone(hip, knee, ankle, target, G, th, ca):
    """Dreht Ober- und Unterschenkel so, dass der Knoechel bei target liegt."""
    d = target - hip
    L = np.linalg.norm(d, axis=-1, keepdims=True)
    a, b = 43.0, 42.0
    s = np.minimum(1, (a + b) * 0.9995 / np.maximum(L, 1e-6))
    d = d * s
    L = L * s
    u = d / L
    pole = knee - hip
    pole = pole - u * np.sum(pole * u, -1, keepdims=True)
    m = np.linalg.norm(pole, axis=-1, keepdims=True)
    fwd = qrot(G[:, th], np.array([1.0, 0, 0]))
    fwd = fwd - u * np.sum(fwd * u, -1, keepdims=True)
    # Bei fast gestrecktem Bein zeigt das Knie nach vorn.
    w = np.clip(m / 4, 0, 1)
    pole = pole / np.maximum(m, 1e-6) * w + fwd / np.linalg.norm(fwd, axis=-1, keepdims=True) * (1 - w)
    pole /= np.linalg.norm(pole, axis=-1, keepdims=True)
    c = np.clip((a * a + L * L - b * b) / (2 * a * L), -1, 1)
    k = hip + u * a * c + pole * a * np.sqrt(1 - c * c)
    t = hip + d
    G[:, th] = qnorm(qmul(qbetween(knee - hip, k - hip), G[:, th]))
    G[:, ca] = qnorm(qmul(qbetween(ankle - knee, t - k), G[:, ca]))


def runs(c):
    """Anfang und Ende aller zusammenhaengenden Stuecke, in denen c gilt"""
    e = np.flatnonzero(np.diff(np.concatenate([[0], c.astype(int), [0]])))
    return list(zip(e[::2], e[1::2]))


def contacts(pos):
    """Wann steht welcher Fuss? Je schneller die Figur, desto mehr darf der Ballen sich noch bewegen."""
    n = len(pos)
    con = np.zeros((n, 2), bool)
    body = np.linalg.norm(np.gradient(smooth(pos[:, 0, :2], 4), axis=0), axis=1) * FPS / 100
    for i, b in enumerate((17, 21)):
        v = np.linalg.norm(np.gradient(pos[:, b], axis=0), axis=1) * FPS / 100
        c = (v < 0.3 + 0.2 * body) & (pos[:, b, 2] < 5.0 + body)
        for a, e in runs(~c):
            if e - a <= 1 and a > 0 and e < n:
                c[a:e] = True
        for a, e in runs(c):
            if e - a < 2:
                c[a:e] = False
        con[:, i] = c
    return con


def ground(pos):
    """So hoch liegt die Sohle in der Aufnahme: Ballen, waehrend er steht."""
    zs = []
    for f, b in ((16, 17), (20, 21)):
        v = np.linalg.norm(np.gradient(pos[:, b], axis=0), axis=1) * FPS / 100
        lim = max(0.25, np.percentile(v, 12) * 1.5)
        low = pos[:, b, 2] < np.percentile(pos[:, b, 2], 40) + 1
        zs.append(pos[(v <= lim) & low, b, 2])
    speed = np.linalg.norm(np.gradient(smooth(pos[:, 0, :2], 4), axis=0), axis=1).mean() * FPS / 100
    if speed > 3:
        # Im schnellen Lauf steht kaum ein Bild lang ein Fuss still, dort zaehlt der tiefste Punkt.
        return np.percentile(np.minimum(pos[:, 17, 2], pos[:, 21, 2]), 6)
    zs = np.concatenate(zs)
    return np.median(zs) if len(zs) else min(np.percentile(pos[:, 17, 2], 8), np.percentile(pos[:, 21, 2], 8))


def make_clip(pel, D):
    pel = pel.astype(float).copy()
    G = qnorm(D.astype(float)).copy()
    pos = fk(pel, G)
    shift = 2.0 - ground(pos)
    pel[:, 2] += shift
    pos[..., 2] += shift
    con = contacts(pos)
    for i, (th, ca, f, b) in enumerate(((14, 15, 16, 17), (18, 19, 20, 21))):
        off = np.zeros((len(pel), 3))
        keys = runs(con[:, i])
        for a, e in keys:
            anchor = np.median(pos[a:e, b], 0)
            anchor[2] = 2.0
            off[a:e] = anchor - pos[a:e, b]
        # Zwischen zwei Kontakten geht die Korrektur weich ueber.
        n = len(pel)
        idx = np.arange(n)
        for j in range(len(keys) + 1):
            s0 = keys[j - 1][1] if j else 0
            s1 = keys[j][0] if j < len(keys) else n
            if s1 <= s0:
                continue
            o0 = off[s0 - 1] if j else (off[s1] if j < len(keys) else np.zeros(3))
            o1 = off[s1] if j < len(keys) else o0
            t = (idx[s0:s1] - s0 + 1) / (s1 - s0 + 1)
            t = t * t * (3 - 2 * t)
            off[s0:s1] = o0 + (o1 - o0) * t[:, None]
        off = np.clip(off, -12, 12)
        target = pos[:, f] + off
        # Nichts darf unter den Boden.
        target[:, 2] += np.maximum(0, 1.5 - (pos[:, b, 2] + off[:, 2]))
        target[:, 2] = np.maximum(target[:, 2], 6.0)
        two_bone(pos[:, th], pos[:, ca], pos[:, f], target, G, th, ca)
    G = qcont(G)
    pos = fk(pel, G)
    root = smooth(pel[:, :2], 5)
    fw = qrot(G[:, 0], np.array([1.0, 0, 0])) + 0.6 * qrot(G[:, 3], np.array([1.0, 0, 0]))
    yaw = smooth(np.unwrap(np.arctan2(fw[:, 1], fw[:, 0])), 6)
    sp = np.linalg.norm(np.gradient(root, axis=0) * FPS / 100, axis=1)
    return dict(pel=pel, G=G, pos=pos, con=con, root=root, yaw=yaw, sp=sp)


def lean(c):
    """Vorlage des Oberkoerpers, 1 entspricht 45 Grad"""
    p = c["pos"]
    return np.linalg.norm(p[:, 3, :2] - p[:, 0, :2], axis=1) / np.maximum(p[:, 3, 2] - p[:, 0, 2], 1)


def idle(c, style):
    """Ruhiges Stehen von mindestens 1,3 s mit beiden Fuessen nebeneinander"""
    p, yaw = c["pos"], c["yaw"]
    d = p[:, 17, :2] - p[:, 21, :2]
    f = np.c_[np.cos(yaw), np.sin(yaw)]
    along = np.abs((d * f).sum(1))
    across = np.abs(d[:, 1] * f[:, 0] - d[:, 0] * f[:, 1])
    drunk = style == "Drunk"
    armed = style == "Armed"
    q = (c["sp"] < (.25 if drunk else .07)) & (np.abs(np.gradient(yaw)) * FPS < (.8 if drunk else .35))
    q &= (along < (45 if armed else 20)) & (across < (60 if armed else 45)) & (p[:, 0, 2] > 78)
    if not drunk:
        q &= (lean(c) < .4) & c["con"].all(1)
    m = np.zeros(len(q), "u1")
    # Kurz vor dem Ende eines Stuecks lohnt sich der Einstieg nicht mehr.
    for a, e in runs(q):
        if e - a >= 40:
            m[a:e - 15] = 32
    return m


def labels(c, style):
    """Bit 0 Gehen, 1 Joggen, 2 Sprint, 3 Stopp und Stand, 4 Drehung, 5 ruhiges Stehen"""
    sp, yaw = c["sp"], c["yaw"]
    n = len(sp)

    def at(x, k):
        """Wert k Bilder spaeter"""
        return x[np.minimum(np.arange(n) + k, n - 1)]

    fut = np.maximum(at(sp, 12), at(sp, 20))
    lo = np.minimum.reduce([at(sp, k) for k in (0, 10, 20, 30)])
    turn = np.abs(at(yaw, 25) - yaw) * 57.3
    m = np.zeros(n, "u1")
    ref = np.maximum(sp, fut)
    m |= ((ref > .35) & (ref < 2.4)).astype("u1") * 1
    m |= ((ref > 1.9) & (ref < 4.7)).astype("u1") * 2
    m |= (ref > 4.0).astype("u1") * 4
    m |= ((lo < .3)).astype("u1") * 8
    m |= (turn > 45).astype("u1") * 16
    # Startet jemand wie aus dem Startblock, taugt das nur fuer den Sprint.
    if style in ("Neutral", "Hurried", "Tired", "Armed"):
        ahead = np.maximum.reduce([at(lean(c), k) for k in range(0, 24, 4)])
        m[ahead > .4] &= 255 - 1
        m[ahead > .55] &= 255 - 2
    return m | idle(c, style)
