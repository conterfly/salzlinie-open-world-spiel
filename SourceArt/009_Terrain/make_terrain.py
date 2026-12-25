"""Erzeugt T_Height_M1.png und T_Surface_M1.png für Modul 009. Eigene Erstellung ohne Fremddaten.

Aufruf im Ordner dieser Datei: python make_terrain.py
Braucht nur Python 3, keine Zusatzpakete. Gleicher Startwert = gleiche Dateien.
Beide PNG-Dateien sind über Git LFS schreibgeschützt, vorher also: git lfs lock <Datei>
"""
import math
import random
import struct
import zlib
from pathlib import Path

SEED = 9
SIZE = 505                 # Rasterpunkte je Seite, Abstand 1 m
MIDDLE = (SIZE - 1) // 2
ZONE_HALF_M = 150          # Bauzone 300 x 300 m, völlig eben
EDGE_M = 90                # auf dieser Strecke wachsen die Hügel zur vollen Höhe
MAX_HILL_M = 24.0          # erlaubt sind 25 m
STEPS_PER_M = 128          # 16-Bit-Werte je Meter bei Scale Z = 100
STEEP = 0.30               # ab diesem Gefälle liegt Erde statt Gras

# Reihenfolge wie in SLSurfaceTypes.cpp, Grauwert = Nummer x 30
ASPHALT, CONCRETE, COBBLE, GRAVEL, GRASS, DIRT, SAND, MUD = range(1, 9)
GRAY_STEP = 30

random.seed(SEED)


def make_noise(cell_m):
    """Weiches Rauschen von 0 bis 1 mit Zufallswerten im Abstand cell_m."""
    count = SIZE // cell_m + 3
    grid = [[random.random() for _ in range(count)] for _ in range(count)]

    def value(x, y):
        gx, gy = x / cell_m, y / cell_m
        ix, iy = int(gx), int(gy)
        fx, fy = gx - ix, gy - iy
        fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
        top = grid[iy][ix] * (1 - fx) + grid[iy][ix + 1] * fx
        bottom = grid[iy + 1][ix] * (1 - fx) + grid[iy + 1][ix + 1] * fx
        return top * (1 - fy) + bottom * fy

    return value


def write_png(path, rows, bit_depth):
    """Graustufen-PNG mit 8 oder 16 Bit."""
    raw = b''.join(b'\0' + (struct.pack(f'>{len(row)}H', *row) if bit_depth == 16 else bytes(row)) for row in rows)

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))

    header = struct.pack('>IIBBBBB', SIZE, SIZE, bit_depth, 0, 0, 0, 0)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def make_heights():
    large, medium, small = make_noise(120), make_noise(48), make_noise(16)
    heights = []
    for y in range(SIZE):
        row = []
        for x in range(SIZE):
            outside = max(abs(x - MIDDLE), abs(y - MIDDLE)) - ZONE_HALF_M
            t = min(max(outside / EDGE_M, 0.0), 1.0)
            rise = t * t * (3 - 2 * t)
            shape = 0.35 + 0.40 * large(x, y) + 0.20 * medium(x, y) + 0.05 * small(x, y)
            row.append(MAX_HILL_M * rise * shape)
        heights.append(row)
    return heights


def get_zone_surface(dx, dy):
    """Belag in der Bauzone, dx und dy in Metern von der Mitte."""
    # Acht Testfelder je 20 x 20 m im Süden, von Asphalt bis Schlamm
    if 115 <= dy < 135 and -80 <= dx < 80:
        return ASPHALT + (dx + 80) // 20
    # Platz für den Straßenblock aus Modul 013
    if abs(dx) <= 60 and abs(dy) <= 45:
        return CONCRETE
    # Rundstrecke, 8 m breit
    if abs(dx) <= 100 and abs(dy) <= 85 and (abs(dx) >= 92 or abs(dy) >= 77):
        return ASPHALT
    return GRASS


def make_surfaces(heights):
    surfaces = []
    for y in range(SIZE):
        row = []
        for x in range(SIZE):
            dx, dy = x - MIDDLE, y - MIDDLE
            if max(abs(dx), abs(dy)) <= ZONE_HALF_M:
                row.append(get_zone_surface(dx, dy))
                continue
            left, right = heights[y][max(x - 1, 0)], heights[y][min(x + 1, SIZE - 1)]
            up, down = heights[max(y - 1, 0)][x], heights[min(y + 1, SIZE - 1)][x]
            slope = math.hypot(right - left, down - up) / 2
            row.append(DIRT if slope > STEEP else GRASS)
        surfaces.append(row)
    return surfaces


def main():
    folder = Path(__file__).parent
    heights = make_heights()
    write_png(folder / 'T_Height_M1.png', [[32768 + round(h * STEPS_PER_M) for h in row] for row in heights], 16)
    write_png(folder / 'T_Surface_M1.png', [[s * GRAY_STEP for s in row] for row in make_surfaces(heights)], 8)
    print(f'Höchster Punkt: {max(map(max, heights)):.1f} m')


if __name__ == '__main__':
    main()
