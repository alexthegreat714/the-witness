"""Loose road material on the Capernaum lane, in centimetres.

generate(height) returns galilee_build.mesh buffers for M_Talus. The caller
supplies a sampler of the triangles people walk on. Keep collision disabled.
"""
from math import cos, sin, tau, pi
from random import Random


# Linear albedos. Dust mutes the contrast between basalt, lime and clay.
STONE = ((.134, .115, .095), (.245, .198, .147), (.286, .232, .157),
         (.123, .110, .093), (.178, .149, .122), (.361, .302, .231))
EARTH = ((.227, .153, .098), (.182, .121, .076), (.248, .177, .108))
POTTERY = ((.331, .146, .064), (.245, .092, .048))
OLIVE = ((.158, .134, .058), (.242, .177, .073), (.112, .112, .051),
         (.192, .128, .057), (.263, .204, .123))
CHAFF = ((.403, .293, .144), (.295, .203, .089), (.336, .223, .103))


def _axis(x):
    # Rough center of traffic. Give the fish counter and its queue room.
    return 17 * sin(.0027 * x - 1.2) + 12 * cos(.0053 * x + 1.2) + (
        41 * max(0., 1 - abs(x + 2910) / 500))


def generate(height):
    """One combined static mesh. Does not advance the level's random stream."""
    rng = Random(7603)
    uniform, pick, chance = rng.uniform, rng.choice, rng.random
    vertices, uv, colors, faces = [], [], [], []
    occupied = {}

    def point(x, y, rise, color, light, u, v):
        vertices.append((x, y, float(height(x, y)) + rise))
        colors.append(tuple(k * light for k in color))
        uv.append((u, v))

    def room(x, y, radius):
        # Prevent pebbles from consuming one another in a dense pocket.
        i, j = int(x // 16), int(y // 16)
        for a in range(i - 1, i + 2):
            for b in range(j - 1, j + 2):
                for px, py, r in occupied.get((a, b), ()):
                    if (x - px)**2 + (y - py)**2 < (r + radius)**2:
                        return False
        occupied.setdefault((i, j), []).append((x, y, radius))
        return True

    def chip(x, y, size, color, soft=False, shard=False):
        # Flush with compacted soil, especially under the soles and wheels.
        edge = min(1., max(0., (abs(y) - 87.) / 139.))
        long = max(.55, min(size, 3.6 + 4.7 * edge))
        short = long * uniform(.41 if not soft else .67, .93)
        if not room(x, y, (long + short) * .42):
            return
        thick = short * (uniform(.22, .49) if soft or shard else uniform(.43, .86))
        thick = max(.16, min(thick, .72 + 2.65 * edge))
        n = rng.randint(4, 6) if not soft else rng.randint(6, 8)
        tiny = long < 1.34
        theta = uniform(0, tau)
        dx, dy = cos(theta), sin(theta)
        tone = uniform(.78, 1.08)
        base = len(vertices)
        step = tau / n
        profile = []
        for i in range(n):
            angle = step * (i + uniform(-.21, .21))
            radius = uniform(.76, 1.19)
            u, v = radius * cos(angle), radius * sin(angle)
            a, b = long * u, short * v
            profile.append((dx * a - dy * b, dy * a + dx * b, u, v))
        # Every skirt crosses the ground, even where the terrain changes
        # gradient. Tops share normals with their edges to soften speculars.
        for a, b, u, v in profile:
            point(x + a, y + b, -.072 if tiny else -.125,
                  color, tone * (.79 if soft else .55), u, v)
        ring = base
        if not tiny:
            ring += n
            for a, b, u, v in profile:
                shrink = uniform(.86, .94) if shard else (
                    uniform(.36, .57) if soft else uniform(.49, .82))
                crown = .84 + u * .09 if shard else uniform(.48, .81) + .13 * v
                point(x + shrink * a, y + shrink * b, thick * crown, color,
                      tone * uniform(.78, 1.09), u * shrink, v * shrink)
            for i in range(n):
                j = (i + 1) % n
                faces.extend(((base + i, ring + i, base + j),
                              (ring + i, ring + j, base + j)))
        center = len(vertices)
        point(x, y, thick * (.87 if shard else 1.), color, tone * 1.06, 0., 0.)
        for i in range(n):
            faces.append((ring + i, center, ring + (i + 1) % n))

    def sweep(x, y, span, depth, count, radius, angle):
        # A broken sliver or clod sheds smaller neighbors. The longest
        # trails run down the lane, some cut diagonally out from the stalls.
        dx, dy = cos(angle), sin(angle)
        parent = EARTH if chance() < .34 else STONE
        family = pick(parent)
        for i in range(count):
            along, across = rng.gauss(0., .53), rng.gauss(0., .51)
            if abs(along) > 1.5 or abs(across) > 1.5:
                continue
            xx = x + dx * span * along - dy * depth * across
            yy = y + dy * span * along + dx * depth * across
            if not (-6337 < xx < 1086 and abs(yy) < 306):
                continue
            # The older strand gravel starts just past Hanan's house.
            if xx > -430 and chance() < (xx + 430) / 1930:
                continue
            scale = radius * (1. if i == 0 else .17 + .73 * chance()**1.7)
            scale /= 1. + .52 * abs(along)
            if abs(abs(yy - _axis(xx)) - 70) < 14:
                scale *= .52
            chip(xx, yy, scale, family if chance() < .62 else pick(parent),
                 soft=parent is EARTH)

    # Traffic pushes broken material into uneven shoulders. A few fine
    # pockets remain between the worn lines and directly under foot.
    for _ in range(236):
        x = uniform(-6330, 1090)
        y = _axis(x) + pick((-1, 1)) * rng.triangular(84., 288., 135.)
        sweep(x, y, uniform(22, 135), uniform(7, 38), rng.randint(9, 28),
              uniform(2.6, 7.6), uniform(-.53, .53))
    for _ in range(97):
        x = uniform(-6300, 1040)
        sweep(x, _axis(x) + uniform(-55, 55), uniform(13, 89), uniform(5, 33),
              rng.randint(3, 14), uniform(1.65, 4.1), uniform(-.78, .78))
    for _ in range(735):
        x, y = uniform(-6320, 1050), uniform(-271, 271)
        chip(x, y, uniform(.62, 1.89 + .011 * abs(y)), pick(STONE))

    # Grit around post holes and the gate. A few burnt-orange chips from
    # the potter's stand and the storage jars on the opposite side.
    for x, y in [(-5510, 188), (-5510, -188), (-4970, 216), (-3830, -216),
                 (-3325, 186), (-2896, 178), (-3044, -81), (-2836, -87),
                 (-2694, -199), (-2537, 185), (-2312, -211), (-1930, -238),
                 (-1641, 191), (-1310, 186), (-730, -211), (-448, -230)]:
        sweep(x, y, 63, 27, 27, uniform(3.5, 5.6), uniform(-1., 1.))
    for x, y in [(-2541, 219), (-2751, 206), (-3460, -202)]:
        for _ in range(rng.randint(4, 11)):
            chip(x + rng.gauss(0, 23), y + rng.gauss(0, 14), uniform(1.8, 4.7),
                 pick(POTTERY), shard=True)

    def litter(x, y, angle, straw):
        # Ridges on the leaves catch raking light, with one tip curling up.
        length = uniform(4., 19.) if straw else uniform(4.4, 10.1)
        width = uniform(.15, .29) if straw else uniform(.61, 1.24)
        dx, dy = cos(angle), sin(angle)
        k = len(vertices)
        bending = uniform(-1., 1.) * length * .086
        lift = uniform(.15, .52) if straw else uniform(.25, .99)
        tone = pick(CHAFF if straw else OLIVE)
        rows = 3 if straw else 4
        cols = 2 if straw else 3
        for j in range(rows):
            t = j / (rows - 1)
            a = (t - .5) * length
            mid = sin(t * pi)
            cut = 1. - .4 * t if straw else .12 + .88 * mid
            for i in range(cols):
                u = 2 * i / (cols - 1) - 1
                b = width * cut * u + bending * mid
                rise = (.035 if straw else .074) + lift * t**3
                rise += (.08 * u if straw else .2 * (1 - abs(u))) * mid
                point(x + dx * a - dy * b, y + dy * a + dx * b, rise, tone,
                      .86 + .131 * u + .084 * mid, t, u)
                if i and j:
                    p = k + j * cols + i
                    faces.extend(((p - cols - 1, p - cols, p - 1),
                                  (p - cols, p, p - 1)))

    # Chaff gathers against crates at the caravan and produce stands.
    # Wind moves fallen olive leaves into quieter pockets by the walls.
    for straw, sites in [
        (True, [(-6130, 177), (-5070, -219), (-4785, 188), (-4537, 209),
                (-3018, 147), (-2850, -159), (-2681, -197), (-2112, -193),
                (-1580, 201), (-469, -212)]),
        (False, [(-6110, -212), (-5702, 194), (-4830, 227), (-3620, 184),
                 (-3330, -184), (-2440, 235), (-1704, 175), (-963, 202),
                 (-639, -179), (238, 221)])]:
        for ox, oy in sites:
            for _ in range(rng.randint(3, 7)):
                x, y = ox + rng.gauss(0, 69), oy + rng.gauss(0, 52)
                yaw = uniform(0., tau)
                for _ in range(rng.randint(6, 16)):
                    xx, yy = x + rng.gauss(0, 29), y + rng.gauss(0, 14)
                    if -6336 < xx < 1086 and 41 < abs(yy) < 306:
                        litter(xx, yy, yaw + rng.gauss(0., .81), straw)
    return vertices, uv, colors, faces


if __name__ == '__main__':
    from math import isfinite
    from strand_detail import floor_height

    points, coords, rgb, triangles = data = generate(floor_height)
    assert data == generate(floor_height), 'scatter changed between runs'
    assert 0 < len(points) == len(coords) == len(rgb) <= 80000
    assert 0 < len(triangles) <= 110000
    for (x, y, z), tex, color in zip(points, coords, rgb):
        assert all(map(isfinite, (x, y, z, *tex, *color)))
        assert -6350 < x < 1100 and abs(y) < 320 and 0 < min(color) <= max(color) < 1.
        rise = z - floor_height(x, y)
        assert -.126 <= rise < (1. if abs(y) < 80 else 3.4)
    for face in triangles:
        assert 0 <= min(face) <= max(face) < len(points)
        (x, y, _), (a, b, _), (c, d, _) = (points[i] for i in face)
        assert (a - x) * (d - y) - (b - y) * (c - x) < -1.e-6
    print(f'Lane fragments: {len(points)} vertices, {len(triangles)} triangles')
