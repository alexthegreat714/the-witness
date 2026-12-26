"""Hand-spun linen as three small tiling pictures: colour variation, normal, roughness."""
from pathlib import Path
import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[1]/'ArtSource/Villager'
N, THREADS = 1024, 96
rng = np.random.default_rng(12)


def wander(rows, amount, knots):
    k = rng.normal(0, 1, (rows, knots))
    t = np.linspace(0, knots, N, endpoint=False)
    i, f = t.astype(int) % knots, t % 1
    f = f*f*(3-2*f)
    return amount*(k[:, i]*(1-f)+k[:, (i+1) % knots]*f)


def yarn(axis):
    """Height and shade of one thread direction. Hand-spun yarn swells and thins."""
    pos = (np.arange(N)+.5)/N*THREADS
    shift, fat, shade = wander(THREADS, .10, 14), 1+wander(THREADS, .16, 40), wander(THREADS, .55, 9)+rng.normal(0, .7, (THREADS, 1))
    h, c = np.zeros((N, N)), np.zeros((N, N))
    for k in range(-1, 2):
        i = (np.floor(pos).astype(int)+k) % THREADS
        d = (pos-np.floor(pos)-k-.5)[:, None]-shift[i]
        q = np.sqrt(np.clip(1-(d/(.52*fat[i]))**2, 0, 1))
        c = np.where(q > h, shade[i], c)
        h = np.maximum(h, q)
    return (h, c) if axis == 0 else (h.T, c.T)


weft, a = yarn(0)
warp, b = yarn(1)
g = (np.arange(N)+.5)/N*THREADS*np.pi
over = np.sin(g)[:, None]*0+np.sign(np.sin(g))[:, None]*np.sign(np.sin(g))[None]
lift = np.cos(g-np.pi/2)[None]*np.sign(np.sin(g))[:, None]
lift2 = np.cos(g-np.pi/2)[:, None]*np.sign(np.sin(g))[None]
top, low = weft*(.62+.38*lift), warp*(.62-.38*lift2)
height = np.maximum(top, low)
shade = np.where(top > low, a, b)
gx = (np.roll(height, -1, 1)-np.roll(height, 1, 1))*1.5
gy = (np.roll(height, -1, 0)-np.roll(height, 1, 0))*1.5
n = np.stack([-gx, -gy, np.ones_like(gx)], -1)
n /= np.linalg.norm(n, axis=-1, keepdims=True)
Image.fromarray(np.uint8(np.round((n*.5+.5)*255))).save(OUT/'linen_normal.png')
colour = np.clip(.80+.055*shade+.22*(height-.75), 0, 1)
rough = np.clip(.90-.08*height, 0, 1)
Image.fromarray(np.uint8(np.stack([colour, rough, height], -1)*255)).save(OUT/'linen_crh.png')
print('linen', colour.mean().round(3), colour.std().round(3), rough.mean().round(3))
