"""TreeGen planting plan for FirstCatch/Kinneret. Distances in Unreal cm.

OLD names only the four tree mesh actors. Sprays contains the old leaves of
both species. Palm contains frond ribs. Boughs holds all their wood. The two
ground-cover generations and the distant orchards have separate actors.
"""
from strand_detail import floor_height

OLD = ('Boughs_Wattle', 'Sprays_Orchard', 'Palm_Orchard', 'Verge_Crown')

# Plan view: X increases towards the lake, Y across the path. Keep both
# landmark olives within the existing shade masks, in harbor_land order.
# Move away from the eaves so the branches have room to fork.
_OLIVES = (
    (857, -518, 542, 31),
    (842, 735, 507, 158),
    (-1030, -422, 542, 294),
    (-1160, 620, 473, 67),
    (1330, -1290, 508, 226),
)

# Old palm anchors on each side were approximately (715,619), (450,1020)
# and (87,1420). Ease the inner pair away from the olives and the middle
# pair beyond the rear house walls. Heights include the top of the fronds.
_PALMS = (
    (768, -795, 813, 82),
    (414, -1182, 754, 213),
    (72, -1386, 673, 343),
    (778, 1018, 743, 246),
    (439, 1228, 645, 119),
    (108, 1363, 707, 18),
)

# Two broken groups on the dry side of the waterfront, clear of the stone
# wall at X ~1140 and the bank at X ~1900. Leave gaps to see the lake.
_GROVES = (
    ('olive', 846, -1770, 417, 116),
    ('olive', 1351, -2231, 381, 12),
    ('palm', 881, -2390, 792, 269),
    ('olive', 1306, 1678, 436, 250),
    ('olive', 827, 2015, 485, 96),
    ('palm', 1365, 2242, 671, 326),
)

def sites():
    """Yield species, x, y, root z, vertical extent, yaw (degrees).

    Place each mesh's centreline at x,y and its base at root z. Include
    a short buried section so wind and small slopes never expose the base.
    """
    for species, rows in (('olive', _OLIVES), ('palm', _PALMS)):
        for x, y, h, yaw in rows:
            yield species, x, y, floor_height(x, y) - 5, h, yaw
    for species, x, y, h, yaw in _GROVES:
        yield species, x, y, floor_height(x, y) - 5, h, yaw

if __name__ == '__main__':
    from math import hypot
    from olive_crowns import TREES
    points = list(sites())
    assert [row[2] for row in points[:5]] == [row[1] for row in TREES]
    for i, (species, x, y, z, height, yaw) in enumerate(points):
        assert abs(y) > 400 and z > -20 and 0 <= yaw < 360
        assert all(hypot(x - a, y - b) > 245 for _, a, b, *_ in points[:i])
        assert all(floor_height(x + dx, y + dy) >= z
                   for dx in (-18, 0, 18) for dy in (-18, 0, 18))
    print('Checked', len(points), 'roots against the triangulated ground and lane')
