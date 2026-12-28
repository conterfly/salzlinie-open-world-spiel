"""Erzeugt den Straßenplan und das Gelände von L_Veyara für Modul 011. Eigene Erstellung ohne Fremddaten.

Aufruf im Ordner dieser Datei: python make_veyara.py
Schreibt fünf SLPlanned*.csv nach SourceData/011_Strassennetz und hierher T_Height_Veyara.png und T_Surface_Veyara.png.
Braucht nur Python 3, keine Zusatzpakete, und weniger als eine Minute. Gleicher Startwert = gleiche Dateien.
Beide PNG-Dateien sind über Git LFS schreibgeschützt, vorher also: git lfs lock <Datei>

Alle Maße in Metern. X zeigt nach Osten, Y nach Süden, Z nach oben. 0 Grad ist Osten, 90 Grad ist Süden.
"""
import csv
import math
import random
import struct
import zlib
from pathlib import Path

SEED = 11
FOLDER = Path(__file__).parent
DATA = FOLDER.parents[1] / 'SourceData' / '011_Strassennetz'

# Wie DA_RoadSettings
CORNER_RADIUS = 3.0
MIN_TURN_RADIUS = 8.0
THROAT = 4.5
CYCLE_SEC = 58.0           # zwei Phasen mit 25 s Grün, 3 s Gelb und 1 s Rot für alle

# Straßenraster der Stadt. Dazwischen passen genau die Baublöcke von Modul 013 mit 96 x 66 m.
COLUMNS = [(-270.35, 'Side'), (-163.45, 'Side'), (-55.0, 'Main'), (53.45, 'Side'), (157.15, 'Alley'), (260.85, 'Side')]
ROWS = [(-195.35, 'Side'), (-118.45, 'Side'), (-40.0, 'Main'), (38.45, 'Side'), (115.35, 'Side')]
MAIN_ROW = 2
MAIN_COLUMN = 2
CITY_Z = 0.03              # Fahrbahn über dem Gelände, wie USLBlockTool::RoadAboveGroundCm

# Kreuzungen mit Ampel (Spalte, Zeile), zusammen 60 Ampeln
LIGHTS = {(c, MAIN_ROW) for c in range(6)} | {(MAIN_COLUMN, r) for r in range(5)} | {(1, 1), (3, 1), (1, 3), (3, 3), (3, 0), (1, 4)}
GREEN_WAVE_MPS = 50 / 3.6

HIGHWAY_RADIUS = 420.0
HIGHWAY_CORNERS = [(720.0, -40.0), (720.0, 800.0), (-730.0, 800.0), (-730.0, -40.0)]
HIGHWAY_RISE = 9.0
HIGHWAY_PIECE = 220.0      # so lang ist ein Actor höchstens, damit er in eine Zelle passt

DIRT_CORNERS = [((-163.45, -330.0), 45.0), ((-340.0, -430.0), 60.0), ((-260.0, -640.0), 70.0), ((-20.0, -720.0), 80.0),
                ((210.0, -610.0), 70.0), ((170.0, -420.0), 60.0), ((53.45, -330.0), 45.0)]
DIRT_RISE = 22.0
DIRT_PIECE = 200.0

# Gelände
SIZE = 2017                # Rasterpunkte je Seite, Abstand 1 m
MIDDLE = (SIZE - 1) // 2
MAX_HILL = 23.0            # erlaubt sind 25 m
CITY_MARGIN = 60.0         # so weit bleibt es rund um die Stadt eben
CITY_EDGE = 220.0          # auf dieser Strecke wachsen die Hügel zur vollen Höhe
ROAD_MARGIN = 30.0
ROAD_EDGE = 130.0
STEPS_PER_M = 128          # 16-Bit-Werte je Meter bei Scale Z = 100
STEEP = 0.30               # ab diesem Gefälle liegt Erde statt Gras
FIELD_CELL = 8             # Raster, in dem der Abstand zur nächsten Straße gerechnet wird

# Reihenfolge wie in SLSurfaceTypes.cpp, Grauwert = Nummer x 30
ASPHALT, CONCRETE, COBBLE, GRAVEL, GRASS, DIRT, SAND, MUD = range(1, 9)
GRAY_STEP = 30


# Straßen

def read_profiles():
    """Halbe Fahrbahnbreite und Spurmitten je Straßentyp aus SLRoadType.csv."""
    profiles = {}
    with open(DATA / 'SLRoadType.csv', encoding='utf-8-sig', newline='') as file:
        for row in csv.DictReader(file, delimiter=';'):
            number = {key: float(row[key].replace(',', '.')) / 100 for key in
                      ('LaneWidthCm', 'MedianWidthCm', 'ParkingWidthCm', 'ShoulderWidthCm')}
            lanes, one_way = int(row['LaneCount']), row['bOneWay'] == 'true'
            width = number['LaneWidthCm']
            inner = -lanes * width / 2 if one_way else number['MedianWidthCm'] / 2
            half = inner + lanes * width + number['ParkingWidthCm'] + number['ShoulderWidthCm']
            profiles[row['Id'].split('.')[1]] = {'half': half, 'one_way': one_way, 'offsets': [inner + width * (i + 0.5) for i in range(lanes)]}
    return profiles


def direction(yaw):
    return math.cos(math.radians(yaw)), math.sin(math.radians(yaw))


def intersect(yaw_a, offset_a, yaw_b, offset_b):
    """Wie Intersect in SLJunctionShape.cpp."""
    (ax, ay), (bx, by) = direction(yaw_a), direction(yaw_b)
    sine, cosine = ax * by - ay * bx, ax * bx + ay * by
    return (offset_a * cosine - offset_b) / sine, (offset_a - offset_b * cosine) / sine


def get_sockets(arms, profiles):
    """Abstand jedes Anschlusses von der Mitte, wie FSLJunctionShape::MakeDistances. arms: (Winkel, Typ, führt hinein)."""
    count = len(arms)
    corner = [CORNER_RADIUS] * count
    for arm in range(count):
        after = (arm + 1) % count
        angle = (arms[after][0] - arms[arm][0]) % 360
        if angle >= 170:
            continue
        along, along_after = intersect(arms[arm][0], profiles[arms[arm][1]]['half'], arms[after][0], -profiles[arms[after][1]]['half'])
        tangent = CORNER_RADIUS / math.tan(math.radians(angle) / 2)
        corner[arm] = max(corner[arm], along + tangent)
        corner[after] = max(corner[after], along_after + tangent)
    socket = [value + THROAT for value in corner]
    for source in range(count):
        for target in range(count):
            clockwise = (arms[target][0] - arms[source][0]) % 360
            coming, going = profiles[arms[source][1]], profiles[arms[target][1]]
            closed = (coming['one_way'] and not arms[source][2]) or (going['one_way'] and arms[target][2])
            if source == target or abs(clockwise - 180) <= 30 or closed:
                continue
            lane = 0 if clockwise < 180 else -1
            along, along_target = intersect(arms[source][0], -coming['offsets'][lane], arms[target][0], going['offsets'][lane])
            between = math.radians(min(clockwise, 360 - clockwise))
            tangent = MIN_TURN_RADIUS / math.tan(between / 2)
            socket[source] = max(socket[source], along + tangent)
            socket[target] = max(socket[target], along_target + tangent)
    return socket


def make_pieces(start, corners, end):
    """Geraden und Bögen durch Ecken mit Radius. Ein Stück: (Punkt an Weg t von 0 bis 1, Richtung, Länge, Winkel)."""
    pieces = []
    place = start
    points = [start] + [corner for corner, _ in corners] + [end]
    for index, (corner, radius) in enumerate(corners):
        after = points[index + 2]
        in_yaw = math.atan2(corner[1] - points[index][1], corner[0] - points[index][0])
        out_yaw = math.atan2(after[1] - corner[1], after[0] - corner[0])
        turn = (out_yaw - in_yaw + math.pi) % (2 * math.pi) - math.pi
        cut = radius * math.tan(abs(turn) / 2)
        arc_start = (corner[0] - math.cos(in_yaw) * cut, corner[1] - math.sin(in_yaw) * cut)
        add_line(pieces, place, arc_start)
        side = math.copysign(1.0, turn)
        middle = (arc_start[0] - math.sin(in_yaw) * radius * side, arc_start[1] + math.cos(in_yaw) * radius * side)
        pieces.append((lambda t, m=middle, r=radius, y=in_yaw, a=turn, s=side:
                       (m[0] + math.sin(y + a * t) * r * s, m[1] - math.cos(y + a * t) * r * s, y + a * t), radius * abs(turn), abs(turn)))
        place = (corner[0] + math.cos(out_yaw) * cut, corner[1] + math.sin(out_yaw) * cut)
    add_line(pieces, place, end)
    return pieces


def add_line(pieces, start, end):
    length = math.dist(start, end)
    if length > 0.01:
        yaw = math.atan2(end[1] - start[1], end[0] - start[0])
        pieces.append((lambda t, a=start, b=end, y=yaw: (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, y), length, 0.0))


def make_long_road(name, kind, edge, start, corners, end, rise, waves, piece_length):
    """Lange Straße aus mehreren Actors. Die Höhe steigt und fällt sanft, an beiden Enden ist sie eben."""
    pieces = make_pieces(start, corners, end)
    total = sum(piece[1] for piece in pieces)

    def get_height(way):
        return CITY_Z + rise * math.sin(math.pi * waves * way / total) ** 2

    def get_grade(way):
        return rise * math.pi * waves / total * math.sin(2 * math.pi * waves * way / total)

    roads = []
    way = 0.0
    for place, length, angle in pieces:
        actors = max(1, math.ceil(length / piece_length))
        # Höchstens 30 Grad und 60 m je Kurvenstück, dann ist der Fehler zum Kreisbogen kleiner als 1 mm.
        steps = max(1, math.ceil(max(math.degrees(angle) / 30, length / 60) / actors))
        for actor in range(actors):
            points = []
            for step in range(steps + 1):
                t = (actor + step / steps) / actors
                x, y, yaw = place(t)
                part = angle / actors / steps
                span = length / actors / steps
                tangent = 4 * length / angle * math.tan(part / 4) if angle > 0 else span
                points.append((x, y, get_height(way + length * t), math.cos(yaw) * tangent, math.sin(yaw) * tangent, get_grade(way + length * t) * span))
            roads.append((f'{name}_{len(roads) + 1:02d}', kind, edge, edge, points))
        way += length
    return roads


def get_offset(column, row):
    """Die Phase der Hauptstraße beginnt umso später, je weiter es zur Mitte der Stadt ist."""
    way = abs(COLUMNS[column][0] - COLUMNS[MAIN_COLUMN][0]) + abs(ROWS[row][0] - ROWS[MAIN_ROW][0])
    return -way / GREEN_WAVE_MPS % CYCLE_SEC


def make_plan(profiles):
    last_column, last_row = len(COLUMNS) - 1, len(ROWS) - 1
    junctions, arms, roads, blocks, sockets = [], [], [], [], {}
    for r, (y, row_type) in enumerate(ROWS):
        for c, (x, column_type) in enumerate(COLUMNS):
            here = []
            if c < last_column:
                here.append((0.0, row_type, False))
            elif r == MAIN_ROW:
                here.append((0.0, 'Highway', False))
            if r < last_row:
                here.append((90.0, column_type, False))
            if c > 0:
                here.append((180.0, row_type, False))
            elif r == MAIN_ROW:
                here.append((180.0, 'Highway', False))
            if r > 0:
                here.append((270.0, column_type, profiles[column_type]['one_way']))
            elif c in (1, 3):
                here.append((270.0, 'Dirt', False))
            name = f'Junction_{c + 1}{r + 1}'
            junctions.append((name, x, y, CITY_Z, (c, r) in LIGHTS, get_offset(c, r) if (c, r) in LIGHTS else 0.0))
            for index, (yaw, kind, inbound) in enumerate(here):
                # Die Ecke im Uhrzeigersinn hinter diesem Arm. Wo ein Baublock steht, bringt er den Gehweg mit.
                after = here[(index + 1) % len(here)][0]
                corner = {0.0: (c, r), 90.0: (c - 1, r), 180.0: (c - 1, r - 1), 270.0: (c, r - 1)}[yaw]
                has_block = (after - yaw) % 360 == 90 and 0 <= corner[0] < last_column and 0 <= corner[1] < last_row
                arms.append((name, yaw, kind, inbound, not has_block))
            for (yaw, _, _), way in zip(here, get_sockets(here, profiles)):
                dx, dy = direction(yaw)
                sockets[c, r, yaw] = (x + dx * way, y + dy * way)

    def add_street(name, kind, left, right, start, end):
        dx, dy = end[0] - start[0], end[1] - start[1]
        roads.append((name, kind, left, right, [(*start, CITY_Z, dx, dy, 0.0), (*end, CITY_Z, dx, dy, 0.0)]))

    for r, (_, kind) in enumerate(ROWS):
        for c in range(last_column):
            add_street(f'Row{r + 1}_{c + 1}', kind, 'Sidewalk' if r == 0 else 'Open', 'Sidewalk' if r == last_row else 'Open',
                       sockets[c, r, 0.0], sockets[c + 1, r, 180.0])
    for c, (_, kind) in enumerate(COLUMNS):
        for r in range(last_row):
            add_street(f'Column{c + 1}_{r + 1}', kind, 'Sidewalk' if c == last_column else 'Open', 'Sidewalk' if c == 0 else 'Open',
                       sockets[c, r, 90.0], sockets[c, r + 1, 270.0])
    for r in range(last_row):
        for c in range(last_column):
            left, right = COLUMNS[c][0] + profiles[COLUMNS[c][1]]['half'], COLUMNS[c + 1][0] - profiles[COLUMNS[c + 1][1]]['half']
            top, bottom = ROWS[r][0] + profiles[ROWS[r][1]]['half'], ROWS[r + 1][0] - profiles[ROWS[r + 1][1]]['half']
            assert abs(right - left - 96) < 0.001 and abs(bottom - top - 66) < 0.001, f'Block {c + 1}{r + 1} passt nicht zwischen die Straßen'
            blocks.append((f'Block_{c + 1}{r + 1}', (left + right) / 2, (top + bottom) / 2))

    ring = make_long_road('Highway', 'Highway', 'Rail', sockets[last_column, MAIN_ROW, 0.0], [(corner, HIGHWAY_RADIUS) for corner in HIGHWAY_CORNERS],
                          sockets[0, MAIN_ROW, 180.0], HIGHWAY_RISE, 2, HIGHWAY_PIECE)
    track = make_long_road('Dirt', 'Dirt', 'Open', sockets[1, 0, 270.0], DIRT_CORNERS, sockets[3, 0, 270.0], DIRT_RISE, 1, DIRT_PIECE)
    return junctions, arms, roads + ring + track, blocks


def to_text(value):
    if isinstance(value, bool):
        return 'true' if value else 'false'
    if isinstance(value, float):
        # Plus 0.0 macht aus -0.0 eine 0.0.
        return f'{round(value, 5) + 0.0:.5f}'.rstrip('0').rstrip('.').replace('.', ',')
    return str(value)


def write_csv(name, header, rows):
    text = '\n'.join([header] + [';'.join(to_text(value) for value in row) for row in rows]) + '\n'
    (DATA / f'{name}.csv').write_bytes(('\ufeff' + text).encode('utf-8'))


def write_plan(junctions, arms, roads, blocks):
    write_csv('SLPlannedJunctions', 'Name;XM;YM;ZM;bHasLights;LightOffsetSec', junctions)
    write_csv('SLPlannedArms', 'Junction;YawDeg;RoadType;bInbound;bSidewalk', arms)
    write_csv('SLPlannedRoads', 'Name;RoadType;LeftEdge;RightEdge', [road[:4] for road in roads])
    write_csv('SLPlannedPoints', 'Road;XM;YM;ZM;TangentXM;TangentYM;TangentZM', [(road[0], *point) for road in roads for point in road[4]])
    write_csv('SLPlannedBlocks', 'Name;XM;YM', blocks)


# Gelände

def make_noise(cell):
    """Weiches Rauschen von 0 bis 1 mit Zufallswerten im Abstand cell. Liefert eine Zeile auf einmal."""
    count = SIZE // cell + 3
    grid = [[random.random() for _ in range(count)] for _ in range(count)]
    columns = []
    for x in range(SIZE):
        share = x % cell / cell
        columns.append((x // cell, share * share * (3 - 2 * share)))

    def get_row(y):
        share = y % cell / cell
        share = share * share * (3 - 2 * share)
        top, bottom = grid[y // cell], grid[y // cell + 1]
        line = [a + (b - a) * share for a, b in zip(top, bottom)]
        return [line[i] + (line[i + 1] - line[i]) * f for i, f in columns]

    return get_row


def smooth(value):
    value = min(max(value, 0.0), 1.0)
    return value * value * (3 - 2 * value)


def get_city_distance(x, y):
    """Abstand vom Rand der Stadt, 0 in der Stadt."""
    outside_x = max(COLUMNS[0][0] - x, x - COLUMNS[-1][0], 0.0)
    outside_y = max(ROWS[0][0] - y, y - ROWS[-1][0], 0.0)
    return math.hypot(outside_x, outside_y)


def make_road_field(roads):
    """Abstand zur nächsten Landstraße und deren Höhe im Raster FIELD_CELL."""
    places = []
    for road in roads:
        if road[1] not in ('Highway', 'Dirt'):
            continue
        points = road[4]
        for a, b in zip(points, points[1:]):
            for step in range(4):
                t = step / 4
                # Kubische Kurve wie im Spline, für den groben Abstand reicht das
                h = (2 * t ** 3 - 3 * t ** 2 + 1, t ** 3 - 2 * t ** 2 + t, 3 * t ** 2 - 2 * t ** 3, t ** 3 - t ** 2)
                places.append(tuple(h[0] * a[i] + h[1] * a[i + 3] + h[2] * b[i] + h[3] * b[i + 3] for i in range(3)))
    count = SIZE // FIELD_CELL + 2
    field = []
    for row in range(count):
        y = row * FIELD_CELL - MIDDLE
        line = []
        for column in range(count):
            x = column * FIELD_CELL - MIDDLE
            nearest = min(places, key=lambda p: (p[0] - x) ** 2 + (p[1] - y) ** 2)
            line.append((math.hypot(nearest[0] - x, nearest[1] - y), nearest[2]))
        field.append(line)
    return field


def make_heights(field):
    large, medium, small = make_noise(260), make_noise(90), make_noise(24)
    heights = []
    for y in range(SIZE):
        rows = large(y), medium(y), small(y)
        fy = y % FIELD_CELL / FIELD_CELL
        near = field[y // FIELD_CELL], field[y // FIELD_CELL + 1]
        world_y = y - MIDDLE
        line = []
        for x in range(SIZE):
            hill = MAX_HILL * (0.10 + 0.55 * rows[0][x] + 0.28 * rows[1][x] + 0.07 * rows[2][x])
            column, fx = x // FIELD_CELL, x % FIELD_CELL / FIELD_CELL
            weights = ((1 - fx) * (1 - fy), near[0][column]), (fx * (1 - fy), near[0][column + 1]), ((1 - fx) * fy, near[1][column]), (fx * fy, near[1][column + 1])
            distance = sum(weight * cell[0] for weight, cell in weights)
            if distance < ROAD_MARGIN + ROAD_EDGE:
                road = sum(weight * cell[1] for weight, cell in weights)
                hill = road + (hill - road) * smooth((distance - ROAD_MARGIN) / ROAD_EDGE)
            line.append(hill * smooth((get_city_distance(x - MIDDLE, world_y) - CITY_MARGIN) / CITY_EDGE))
        heights.append(line)
    return heights


def get_flat_surface(x, y):
    """Belag in und um die Stadt. Unter den Straßen malt sl.Map.CreateWorld später Schotter."""
    # Acht Testfelder je 20 x 20 m südlich der Stadt, von Asphalt bis Schlamm
    if 140 <= y < 160 and -80 <= x < 80:
        return ASPHALT + int((x + 80) // 20)
    return CONCRETE if get_city_distance(x, y) == 0 else GRASS


def make_surfaces(heights):
    surfaces = []
    for y in range(SIZE):
        above, line, below = heights[max(y - 1, 0)], heights[y], heights[min(y + 1, SIZE - 1)]
        row = bytearray()
        for x in range(SIZE):
            if get_city_distance(x - MIDDLE, y - MIDDLE) <= CITY_MARGIN:
                row.append(get_flat_surface(x - MIDDLE, y - MIDDLE) * GRAY_STEP)
                continue
            slope = math.hypot(line[min(x + 1, SIZE - 1)] - line[max(x - 1, 0)], below[x] - above[x]) / 2
            row.append((DIRT if slope > STEEP else GRASS) * GRAY_STEP)
        surfaces.append(row)
    return surfaces


def write_png(path, rows, bit_depth):
    """Graustufen-PNG mit 8 oder 16 Bit."""
    raw = b''.join(b'\0' + (struct.pack(f'>{len(row)}H', *row) if bit_depth == 16 else bytes(row)) for row in rows)

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))

    header = struct.pack('>IIBBBBB', SIZE, SIZE, bit_depth, 0, 0, 0, 0)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def main():
    random.seed(SEED)
    profiles = read_profiles()
    junctions, arms, roads, blocks = make_plan(profiles)
    write_plan(junctions, arms, roads, blocks)
    with_lights = {junction[0] for junction in junctions if junction[4]}
    lights = sum(1 for arm in arms if arm[0] in with_lights and (arm[3] or not profiles[arm[2]]['one_way']))
    length = sum(math.dist(a[:3], b[:3]) for road in roads for a, b in zip(road[4], road[4][1:]))
    print(f'{len(junctions)} Kreuzungen, {lights} Ampeln, {len(roads)} Straßen, {length / 1000:.1f} km, {len(blocks)} Blöcke')

    heights = make_heights(make_road_field(roads))
    write_png(FOLDER / 'T_Height_Veyara.png', [[32768 + round(value * STEPS_PER_M) for value in row] for row in heights], 16)
    write_png(FOLDER / 'T_Surface_Veyara.png', make_surfaces(heights), 8)
    print(f'Höchster Punkt: {max(map(max, heights)):.1f} m')


if __name__ == '__main__':
    main()
