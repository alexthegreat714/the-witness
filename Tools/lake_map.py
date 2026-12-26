"""Draws the map he carries: ink on parchment, from the land itself, its roads and its towns.

python -B Tools/lake_map.py    writes Unreal/Content/Town/lake_map.jpg, which the game shows on M
"""
import json
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd
ROOT = Path(__file__).resolve().parents[1]
WIDE, DEEP = 2268, 3150                     # metres
K = .64                                     # pixels to a metre
SIZE = (round(WIDE*K), round(DEEP*K))
INK, FAINT, WASH = (58, 38, 22), (122, 92, 60), (150, 162, 150)
# The name on the map, and where it is written from its place, in pixels.
TOWNS = {'Capernaum': (0, -34), 'Chorazin': (0, 22), 'Bethsaida': (0, -36), 'Magdala': (-8, 24), 'Tiberias': (-88, -10), 'Hippos': (-6, 24)}
PLACES = {'Warm springs (Tabgha)': ('The springs', (-20, 12)), "Shepherds' hills": ("Shepherds' hills", (0, 10)), "Lepers' camp": ("Lepers' camp", (0, 10)), 'Toll post at the Jordan': ('Toll post', (56, -8)),
          'Gennesaret plain': ('Plain of Gennesaret', (0, 0)), 'Farmsteads': ('Farms', (0, 10)), 'Arbel cliffs and caves': ('Arbel', (-44, -16)),
          'Inn on the Tiberias road': ('The inn', (-48, -8)), 'Hot springs (Hammat)': ('Hammath', (-60, -8)), 'Jordan outlet (south edge)': ('The Jordan', (64, -10)), 'Tel Kinrot (ruin mound)': ('Kinnereth, a ruin', (-86, -4)),
          'Tel Bet Yerah (ruin mound)': ('An old mound', (-76, -6))}


def main():
    rng = np.random.default_rng(27)
    high = (np.fromfile(ROOT/'Unreal/Saved/LakeRegion/height.r16', '<u2').reshape(3151, 2269).astype(np.float32)-6483)*.00171875*100/100
    high = np.asarray(Image.fromarray(high).resize(SIZE, Image.BILINEAR))
    wide, deep = SIZE
    # Parchment: a warm sheet, blotched, darker toward its edges.
    blot = sum(nd.gaussian_filter(rng.standard_normal((deep, wide)), s)*s*w for s, w in ((3, .8), (18, 1.4), (90, 2.4)))
    y, x = np.mgrid[0:deep, 0:wide]; rim = np.minimum.reduce([x, y, wide-1-x, deep-1-y])
    sheet = np.array([226, 205, 164], np.float32)+blot[..., None]*np.array([4.2, 4.4, 4.6])-(np.clip(1-rim/70, 0, 1)**2)[..., None]*np.array([64, 70, 70])
    # The shore wavers a little, as a hand does.
    waver = nd.gaussian_filter(rng.standard_normal((2, deep, wide)), (0, 7, 7))*9
    land = nd.gaussian_filter(nd.map_coordinates(high, [y+waver[0], x+waver[1]], order=1, mode='nearest'), 1.2)
    parts, many = nd.label(land < 0); sizes = nd.sum(land < 0, parts, range(1, many+1)); lake = parts == 1+int(np.argmax(sizes))
    out = nd.distance_transform_edt(lake)
    sheet = np.where(lake[..., None], sheet*.80+np.array(WASH)*.20, sheet)
    ink = np.zeros((deep, wide), np.float32)
    for at, strong, thick in ((0, .95, 1.5), (7, .42, .7), (14, .30, .6), (23, .20, .5), (34, .13, .5)):
        ink = np.maximum(ink, np.where(lake, strong*np.clip(thick+.5-np.abs(out-at-1), 0, 1), 0))
    # Hills are short strokes that run down the slope, thicker the steeper it is.
    smooth = nd.gaussian_filter(high, 6); gy, gx = np.gradient(smooth, 1/K); steep = np.hypot(gx, gy)
    lines = Image.new('L', (wide*2, deep*2)); pen = ImageDraw.Draw(lines)
    for cy in range(8, deep-8, 9):
        for cx in range(8, wide-8, 8):
            px, py = cx+rng.uniform(-3, 3), cy+rng.uniform(-3, 3); s = steep[int(py), int(px)]
            if lake[int(py), int(px)] or s < .14 or rng.random() > (s-.10)*3.2: continue
            dx, dy = -gx[int(py), int(px)]/s, -gy[int(py), int(px)]/s; long = 5+min(s, .8)*13
            pen.line([px*2, py*2, (px+dx*long)*2, (py+dy*long)*2], fill=int(70+min(s, .9)*120), width=2 if s < .4 else 3)
    ink = np.maximum(ink, np.asarray(lines.resize(SIZE, Image.LANCZOS), np.float32)/255*.8)
    page = Image.fromarray(np.clip(sheet*(1-ink[..., None])+np.array(INK)*ink[..., None], 0, 255).astype(np.uint8)); big = page.resize((wide*2, deep*2), Image.BICUBIC); pen = ImageDraw.Draw(big)
    P = lambda p: (p[0]*K*2, p[1]*K*2)
    river = json.load(open(ROOT/'ArtSource/LakeRegion/river.json'))['points_game_m']; pen.line([P(p) for p in river], fill=(104, 112, 104), width=9, joint='curve')
    for road in json.load(open(ROOT/'ArtSource/LakeRegion/roads.json'))['roads']:
        line = [P(p) for p in road['points_game_m']]; main_road = road['kind'] == 'main'; gone, on = 0, True
        for a, b in zip(line, line[1:]):
            gone += float(np.hypot(b[0]-a[0], b[1]-a[1]))
            if on: pen.line([a, b], fill=INK if main_road else FAINT, width=5 if main_road else 4)
            if gone > (26 if on else 11)*(1 if main_road else .7): gone, on = 0, not on
    face = str(ROOT/'Unreal/Content/Lettering/SourceSerif4-Semibold.ttf'); name, small, title = (ImageFont.truetype(face, s) for s in (50, 31, 84))

    def write(at, words, font, ink):
        for d in ((-3, 0), (3, 0), (0, -3), (0, 3)): pen.text((at[0]+d[0], at[1]+d[1]), words, font=font, fill=(226, 206, 166), anchor='mm')
        pen.text(at, words, font=font, fill=ink, anchor='mm')
    where = {p['name']: (p['game_x_m'], p['game_y_m']) for p in json.load(open(ROOT/'ArtSource/LakeRegion/locations.json'))['places']}
    # What the towns' own plans made of the first places.
    where |= {'Hippos': (2110, 1990), 'Tiberias': (720, 2010), 'Bethsaida': (1770, 330), 'Magdala': (470, 1290), 'Chorazin': (1040, 160), 'Toll post at the Jordan': (1701, 536)}
    for town, off in TOWNS.items():
        cx, cy = P(where[town])
        for bx, by, s in ((-24, 6, 17), (-4, -8, 20), (18, 4, 18), (2, 14, 15)):
            pen.rectangle([cx+bx-s/2, cy+by-s/2, cx+bx+s/2, cy+by+s/2], fill=(214, 186, 140), outline=INK, width=3); pen.line([cx+bx, cy+by+s/2, cx+bx, cy+by+s/8], fill=INK, width=3)
        write((cx+off[0]*2, cy+off[1]*2), town, name, INK)
    for key, (words, off) in PLACES.items():
        cx, cy = P(where[key])
        if off != (0, 0): pen.ellipse([cx-5, cy-5, cx+5, cy+5], fill=FAINT)
        write((cx+off[0]*2, cy+off[1]*2), words, small, (96, 66, 40))
    lx, ly = P((1420, 1500)); write((lx, ly-56), 'The Lake of', small, (76, 84, 78)); write((lx, ly), 'Gennesaret', title, (66, 76, 72))
    nx, ny = P((2090, 150)); pen.line([nx, ny+46, nx, ny-34], fill=INK, width=4); pen.polygon([(nx-11, ny-22), (nx, ny-54), (nx+11, ny-22)], fill=INK); write((nx, ny-78), 'N', small, INK)
    to = ROOT/'Unreal/Content/Town/lake_map.jpg'; big.resize(SIZE, Image.LANCZOS).save(to, quality=90); print('CHECK map', SIZE, to.stat().st_size)


main()
