"""Rechnet SourceData/021_Beleuchtung/SLLightCurve.csv für Modul 021 aus. Eigene Erstellung ohne Fremddaten.

Aufruf im Ordner dieser Datei: python make_light_curve.py
Braucht Python 3 und das Paket numpy (pip install numpy).

Gegeben ist, wie hell es am Boden sein soll. Gesucht ist, wie hell Sonne und Mond außerhalb der
Atmosphäre leuchten müssen. Dazu bildet das Skript die Standard-Atmosphäre der Engine nach:
  Boden = Licht außen x (Durchlässigkeit x sin(Höhe) + Himmelsanteil)
Bei anderen Werten in der Komponente SkyAtmosphere passt die Kurve nicht mehr. Dann ATMOSPHÄRE ändern
und das Skript neu ausführen.
"""
import csv
from pathlib import Path

import numpy as np

# Vorgaben aus Modul 021
NOON_LUX = 100000.0
LOW_SUN_LUX = 20000.0
LOW_SUN_DEG = 10.0
FULL_MOON_LUX = 0.2
STAR_LUX = 0.002
LATITUDE_DEG = 33.0
MINUTES_PER_DAY = 48.0      # DA_ClockSettings
MAX_CHANGE_PER_SEC = 0.085  # erlaubt sind 10 % je Sekunde
DUSK_START_DEG = -10.0      # darunter hilft ein schwaches Licht von oben, siehe main
STAR_START_DEG = -4.0       # hier beginnen die Sterne zu leuchten, bei STAR_FULL_DEG sind sie voll da
STAR_FULL_DEG = -8.0

# ATMOSPHÄRE: Standardwerte von USkyAtmosphereComponent, Längen in km, Koeffizienten in 1/km
GROUND_KM, TOP_KM = 6360.0, 6420.0
RAYLEIGH = np.array([0.005802, 0.013558, 0.033100])
MIE_SCATTER, MIE_EXTINCT, MIE_G = 0.003996, 0.004440, 0.8
OZONE = np.array([0.000650, 0.001881, 0.000085])
GROUND_ALBEDO = 0.4
LUMINANCE = np.array([0.2126, 0.7152, 0.0722])

SUN_RADIUS_DEG = 0.265
VIEWER_KM = GROUND_KM + 0.005


def densities(height):
    height = np.maximum(height, 0.0)
    ozone = np.where(height < 25.0, (height - 25.0) / 15.0 + 1.0, 1.0 - (height - 25.0) / 15.0)
    return np.exp(-height / 8.0), np.exp(-height / 1.2), np.clip(ozone, 0.0, 1.0)


def extinction(height):
    rayleigh, mie, ozone = densities(height)
    return rayleigh[..., None] * RAYLEIGH + (mie * MIE_EXTINCT)[..., None] + ozone[..., None] * OZONE


def distance_to_top(radius, mu):
    return -radius * mu + np.sqrt(np.maximum(0.0, radius * radius * (mu * mu - 1.0) + TOP_KM * TOP_KM))


def distance_to_ground(radius, mu):
    """Negativ, wenn der Strahl den Boden verfehlt."""
    root = radius * radius * (mu * mu - 1.0) + GROUND_KM * GROUND_KM
    return np.where((root >= 0.0) & (mu < 0.0), -radius * mu - np.sqrt(np.maximum(0.0, root)), -1.0)


def horizon(radius):
    return -np.sqrt(np.maximum(0.0, 1.0 - (GROUND_KM / np.maximum(radius, GROUND_KM)) ** 2))


class Transmittance:
    """Durchlässigkeit bis zum Rand der Atmosphäre als Tabelle über Höhe und Winkel."""
    HEIGHTS, ANGLES, STEPS = 160, 512, 400

    def __init__(self):
        radii = GROUND_KM + np.linspace(0.0, 1.0, self.HEIGHTS) ** 2 * (TOP_KM - GROUND_KM)
        self.table = np.zeros((self.HEIGHTS, self.ANGLES, 3))
        step = (np.arange(self.STEPS) + 0.5) / self.STEPS
        for index, radius in enumerate(radii):
            low = horizon(radius)
            mu = low + (1.0 - low) * np.linspace(0.0, 1.0, self.ANGLES) ** 2.5
            length = distance_to_top(radius, mu)
            along = length[:, None] * step
            height = np.sqrt(radius ** 2 + along ** 2 + 2.0 * radius * mu[:, None] * along) - GROUND_KM
            self.table[index] = np.exp(-(extinction(height) * (length[:, None, None] / self.STEPS)).sum(1))

    def look_up(self, radius, mu):
        row = np.sqrt(np.clip(radius - GROUND_KM, 0.0, TOP_KM - GROUND_KM) / (TOP_KM - GROUND_KM)) * (self.HEIGHTS - 1)
        low = horizon(radius)
        column = np.clip((mu - low) / (1.0 - low), 0.0, 1.0) ** 0.4 * (self.ANGLES - 1)
        value = interpolate(self.table, row, column)
        # Die Sonnenscheibe verschwindet nicht schlagartig hinter dem Horizont.
        visible = np.clip((mu - low) / np.sin(np.radians(SUN_RADIUS_DEG)) * 0.5 + 0.5, 0.0, 1.0)
        return value * visible[..., None]


def interpolate(table, row, column):
    y = np.clip(np.floor(row).astype(int), 0, table.shape[0] - 2)
    x = np.clip(np.floor(column).astype(int), 0, table.shape[1] - 2)
    fy, fx = np.clip(row - y, 0.0, 1.0)[..., None], np.clip(column - x, 0.0, 1.0)[..., None]
    upper = table[y, x] * (1.0 - fx) + table[y, x + 1] * fx
    lower = table[y + 1, x] * (1.0 - fx) + table[y + 1, x + 1] * fx
    return upper * (1.0 - fy) + lower * fy


class Sky:
    """Himmelslicht mit Einfach- und Mehrfachstreuung (Verfahren von S. Hillaire, 2020)."""
    HEIGHTS, ANGLES = 32, 128

    def __init__(self):
        self.transmittance = Transmittance()
        self.multiple = None
        directions = self.sphere(16)
        table = np.zeros((self.HEIGHTS, self.ANGLES, 3))
        for row in range(self.HEIGHTS):
            radius = GROUND_KM + ((row + 0.5) / self.HEIGHTS) ** 2 * (TOP_KM - GROUND_KM)
            for column, mu in enumerate(np.linspace(-1.0, 1.0, self.ANGLES)):
                sun = np.array([np.sqrt(max(0.0, 1.0 - mu * mu)), 0.0, mu])
                light, scattered = self.march(radius, directions, sun, 60, isotropic=True)
                table[row, column] = light.mean(0) / (1.0 - scattered.mean(0))
        self.multiple = table

    @staticmethod
    def sphere(count):
        steps = (np.arange(count) + 0.5) / count
        z, angle = np.meshgrid(1.0 - 2.0 * steps, 2.0 * np.pi * steps, indexing='ij')
        side = np.sqrt(1.0 - z * z)
        return np.stack([side * np.cos(angle), side * np.sin(angle), z], -1).reshape(-1, 3)

    def march(self, radius, directions, sun, count, isotropic=False):
        """Leuchtdichte je Richtung und der Anteil, den eine gleichmäßig helle Umgebung beisteuert."""
        ground = distance_to_ground(radius, directions[:, 2])
        length = np.where(ground > 0.0, ground, distance_to_top(radius, directions[:, 2]))
        start, end = (np.arange(count) / count) ** 2, ((np.arange(count) + 1) / count) ** 2
        step = (end - start) * length[:, None]
        points = ((start + end) / 2.0)[None, :, None] * length[:, None, None] * directions[:, None, :]
        points[..., 2] += radius
        distance = np.linalg.norm(points, axis=-1)
        height, sun_mu = distance - GROUND_KM, (points * sun).sum(-1) / distance

        absorbed = extinction(height)
        passed = np.exp(-absorbed * step[..., None])
        before = np.concatenate([np.ones((len(directions), 1, 3)), np.cumprod(passed, 1)[:, :-1]], 1)
        rayleigh, mie, _ = densities(height)
        rayleigh = rayleigh[..., None] * RAYLEIGH
        mie = (mie * MIE_SCATTER)[..., None] * np.ones(3)
        if isotropic:
            source = (rayleigh + mie) / (4.0 * np.pi)
        else:
            cosine = (directions * sun).sum(-1)[:, None, None]
            mie_phase = 3.0 / (8.0 * np.pi) * (1.0 - MIE_G ** 2) / (2.0 + MIE_G ** 2) * (1.0 + cosine ** 2) \
                / np.maximum(1e-9, 1.0 + MIE_G ** 2 - 2.0 * MIE_G * cosine) ** 1.5
            source = rayleigh * 3.0 / (16.0 * np.pi) * (1.0 + cosine ** 2) + mie * mie_phase
        source = source * self.transmittance.look_up(distance, sun_mu)
        if self.multiple is not None:
            row = np.sqrt(np.clip(height, 0.0, TOP_KM - GROUND_KM) / (TOP_KM - GROUND_KM)) * self.HEIGHTS - 0.5
            source = source + (rayleigh + mie) * interpolate(self.multiple, row, (sun_mu + 1.0) / 2.0 * (self.ANGLES - 1))

        integral = before * (1.0 - passed) / np.maximum(absorbed, 1e-12)
        light, scattered = (integral * source).sum(1), (integral * (rayleigh + mie)).sum(1)
        hit = ground > 0.0
        if hit.any():
            spots = length[:, None] * directions
            spots[:, 2] += radius
            spot_mu = (spots * sun).sum(1) / np.linalg.norm(spots, axis=1)
            bounce = self.transmittance.look_up(np.full(len(directions), GROUND_KM + 0.001), spot_mu)
            light = light + (hit * np.maximum(spot_mu, 0.0))[:, None] * np.prod(passed, 1) * bounce * GROUND_ALBEDO / np.pi
        return light, scattered

    def share(self, height_deg):
        """Himmelslicht auf waagerechter Fläche je Lux außerhalb der Atmosphäre."""
        angle = np.radians(height_deg)
        z = np.sqrt((np.arange(48) + 0.5) / 48)
        turn = (np.arange(96) + 0.5) / 96 * np.pi
        z, turn = np.meshgrid(z, turn, indexing='ij')
        side = np.sqrt(1.0 - z * z)
        directions = np.stack([side * np.cos(turn), side * np.sin(turn), z], -1).reshape(-1, 3)
        light, _ = self.march(VIEWER_KM, directions, np.array([np.cos(angle), 0.0, np.sin(angle)]), 96)
        return float(light.mean(0) @ LUMINANCE * np.pi)


def store_like_engine(value):
    """Rundet wie das Texturformat R11G11B10 der Himmelstabelle. Sehr kleine Werte gehen dabei verloren."""
    exponent = np.maximum(np.floor(np.log2(np.maximum(value, 1e-30))), -14.0)
    step = 2.0 ** (exponent - np.array([6.0, 6.0, 5.0]))
    return np.floor(value / step) * step


def ground_transmittance(height_deg):
    """Durchlässigkeit, mit der die Engine das direkte Licht rechnet: 15 Schritte ab 500 m Höhe."""
    angle, radius, steps = np.radians(height_deg), GROUND_KM + 0.5, 15
    length = distance_to_top(radius, np.sin(angle))
    along = length * np.arange(steps) / steps
    height = np.hypot(np.cos(angle) * along, radius + np.sin(angle) * along) - GROUND_KM
    # Anders als oben bleibt die Dichte unter dem Boden nicht stehen, sie wächst weiter.
    ozone = densities(height)[2]
    depth = np.exp(-height / 8.0)[:, None] * RAYLEIGH + (np.exp(-height / 1.2) * MIE_EXTINCT)[:, None] + ozone[:, None] * OZONE
    return float(np.exp(-depth.sum(0) * length / steps) @ LUMINANCE)


def main():
    sky = Sky()
    sky.multiple = store_like_engine(sky.multiple)
    noon_deg = 90.0 - LATITUDE_DEG
    heights = [h / 2.0 for h in range(-40, 2)] + [float(h) for h in range(1, 20)] + [float(h) for h in range(20, 91, 5)] + [noon_deg]
    heights = sorted(set(heights))
    share = {h: sky.share(h) for h in heights}
    gain = {h: ground_transmittance(h) * max(0.0, np.sin(np.radians(h))) + share[h] for h in heights}

    # Ab 10 Grad ist die Helligkeit am Boden vorgegeben, die Kurve geht durch beide Messwerte.
    sine = lambda h: np.sin(np.radians(h))
    power = np.log(LOW_SUN_LUX / NOON_LUX) / np.log(sine(LOW_SUN_DEG) / sine(noon_deg))
    sun = {h: NOON_LUX * (sine(h) / sine(noon_deg)) ** power / gain[h] for h in heights if h >= LOW_SUN_DEG}
    # Darunter leuchtet die Sonne außen gleich stark, die Atmosphäre macht es dunkel.
    sun.update({h: sun[LOW_SUN_DEG] for h in heights if h < LOW_SUN_DEG})
    moon = {h: (FULL_MOON_LUX - STAR_LUX) / NOON_LUX * sun[h] if h >= -8.0 else 0.0 for h in heights}

    # Ein Spieltag dauert Minuten statt Stunden, also läuft auch die Dämmerung schneller ab als in Wirklichkeit.
    # Damit es nie mehr als 8,5 % je Sekunde dunkler wird, scheint die Sonne unter dem Horizont heller weiter.
    # Ab DUSK_START_DEG reicht das nicht, denn dort rundet die Himmelstabelle der Engine auf fast nichts ab.
    # Den Rest bringt NightLx, ein Licht senkrecht von oben ohne Schatten. Es enthält auch die Sterne.
    degrees_per_sec = 360.0 / (MINUTES_PER_DAY * 60.0) * np.cos(np.radians(LATITUDE_DEG))
    slope = MAX_CHANGE_PER_SEC / degrees_per_sec
    night = {h: STAR_LUX * float(np.clip((h - STAR_START_DEG) / (STAR_FULL_DEG - STAR_START_DEG), 0.0, 1.0)) for h in heights}
    last, ground = 0.0, sun[0.0] * gain[0.0] + STAR_LUX
    for h in reversed([h for h in heights if h < 0.0]):
        ground = max(sun[LOW_SUN_DEG] * gain[h] + STAR_LUX, ground * np.exp(-slope * (last - h)))
        last = h
        # Sobald nur noch das Sternenlicht übrig wäre, ist die Dämmerung vorbei.
        wanted = ground - STAR_LUX if ground > STAR_LUX * 1.05 else 0.0
        if h >= DUSK_START_DEG:
            sun[h] = wanted / gain[h]
        else:
            sun[h] = sun[DUSK_START_DEG] if wanted > 0.0 else 0.0
            night[h] += max(0.0, wanted - sun[h] * gain[h])

    target = Path(__file__).resolve().parents[2] / 'SourceData' / '021_Beleuchtung' / 'SLLightCurve.csv'
    number = lambda value: np.format_float_positional(float(f'{value:.5g}'), trim='-').replace('.', ',')
    # Semikolon, Dezimalkomma und BOM, damit ein deutsches Excel die Datei richtig öffnet.
    with target.open('w', newline='', encoding='utf-8-sig') as file:
        writer = csv.writer(file, delimiter=';', lineterminator='\n')
        writer.writerow(['HeightDeg', 'SunLx', 'MoonLx', 'NightLx', 'SkyShare01'])
        for h in heights:
            writer.writerow([number(value) for value in (h, sun[h], moon[h], night[h], share[h])])
    for h in heights:
        print(f'{h:6.1f} Grad: außen {sun[h]:10.0f} lx, Boden {sun[h] * gain[h]:11.5g} lx, Nachtlicht {night[h]:.4g} lx, Mond {moon[h] * gain[h]:.4g} lx')


if __name__ == '__main__':
    main()
