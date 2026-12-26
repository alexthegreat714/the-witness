"""Draw the walking map Mission 2 finds its ways on. Usage: lake_path_map.py <run folder> <picture>, after a run with -LakePathMap."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
f = next(Path(sys.argv[1]).rglob('walking_*.bin')); w, d = map(int, f.stem.split('_')[1:]); raw = f.read_bytes()
z = np.frombuffer(raw[:w*d*4], '<f4').reshape(d, w); free = np.frombuffer(raw[w*d*4:], 'u1').reshape(d, w)
c = np.zeros((d, w, 3), 'u1'); t = np.clip((z+60)/900, 0, 1); c[..., 0], c[..., 1], c[..., 2] = 60+190*t, 90+120*t, 200-150*t
c[free == 0] = (90, 20, 20); c[z < -1e5] = 0
Image.fromarray(c[::-1]).resize((w*5, d*5), 0).save(sys.argv[2])
a, b = -36, -8.5                                   # the shed's gate, in town metres from (-72, -19)
i, j = int((a+72)/.4), int((b+19)/.4)
for y in range(j+18, j-10, -1): print(f'{-19+y*.4:6.1f}', ' '.join(f'{int(z[y, x]):4d}' if free[y, x] else ('   #' if z[y, x] < -1e5 else '   x') for x in range(i-9, i+10)))
