"""What Out of Sight needs: the soldiers' torches, the lepers' hoods, and the blanket Ezra lies under.

Run by capernaum_kit.py, or alone to add its pieces to kit.json; then run_shore.py capernaum_install.py.
"""
import json, math
import numpy as np
import capernaum_kit as K
RAG = np.array(K.LINEN)*(.50, .47, .43)


def torch():
    """Held at 0, the burning end up along z."""
    m = K.Mesh(); m.log((0, 0, -.14), (0, 0, .50), .015, .020, 'Wood', np.array(K.WOOD)*.8, 9, 5, .003, 4)
    a = np.linspace(0, 2*math.pi*6, 80); m.cord(np.stack([.027*np.cos(a), .027*np.sin(a), .47+a/(12*math.pi)*.13], -1), .013, 'Cloth', (.035, .026, .020), 6)
    m.log((0, 0, .47), (0, 0, .615), .024, .030, 'Wood', (.05, .03, .02), 9); m.write('Torch')


def hood():
    """Worn by someone facing +Y, the middle of the head at 0: an old cloth over the head that hangs in folds to the shoulders, and a rag over the mouth."""
    m = K.Mesh(); r = np.random.default_rng(12); p = r.uniform(0, 6.28, 9)
    # az is 0 in front. Down the back and sides it reaches the shoulders; in front it is open from the brow to the chest.
    az, v = np.meshgrid(np.linspace(-math.pi, math.pi, 97), np.linspace(0, 1, 44)); side = np.clip((np.abs(az)-.62)/.55, 0, 1); side = side*side*(3-2*side)
    hem = -.285+.030*np.sin(az*3+p[0])+.014*np.sin(az*11+p[1])-.03*np.cos(az); brow = .066+.010*np.sin(az*5+p[2]); low = brow*(1-side)+hem*side
    z = .152+(low-.152)*v**1.2; down = np.clip(.03-z, 0, 1)
    wide = np.where(z > 0, .108*np.sqrt(np.clip(1-(z/.156)**2, 0, 1)), .108)+.03*np.clip(down/.12, 0, 1)+.30*np.clip(down-.15, 0, 1)
    fold = .013*np.sin(az*8+p[3]+z*6)+.008*np.sin(az*15+p[4]-z*11)+.005*np.sin(az*23+p[5]); wide = wide+fold*np.clip(down/.16, .12, 1)*np.clip(v*3, 0, 1)
    wide = wide+.010*np.exp(-((np.abs(az)-.95)/.22)**2)*np.clip(v*2-.6, 0, 1)            # the edge turned back beside the face
    tone = RAG*(1+.10*np.sin(p[6]))
    for k in (0, 1): w = wide-k*.004; m.grid(np.stack([w*np.sin(az), w*np.cos(az)*1.20-.012, z-k*.003], -1), 'Cloth', tone*(1-.4*k), ('to' if k else 'from', (0, 0, -.02)))
    # The rag: under the nose, sagging, knotted out of sight at the back.
    az, v = np.meshgrid(np.linspace(-1.7, 1.7, 61), np.linspace(0, 1, 22)); near = np.cos(np.clip(np.abs(az), 0, 1.57)); top = -.052+.030*(1-near); foot = -.125-.050*near**2+.007*np.sin(az*7+p[7])
    z = top+(foot-top)*v; wide = .100+.010*near-.016*np.clip(v-.45, 0, 1)*near+.0045*np.sin(v*17+az*az*2.2+p[8])*near+.003*np.sin(az*11+v*5)
    for k in (0, 1): w = wide-k*.004; m.grid(np.stack([w*np.sin(az), w*np.cos(az)*1.30-.002, z], -1), 'Cloth', RAG*(.72-.25*k), ('to' if k else 'from', (0, 0, -.08)))
    m.write('RagHood')


def blanket():
    """Over a man on his back from the chest to the feet, his feet along x."""
    m = K.Mesh(); x, y = np.meshgrid(np.linspace(-.42, 1.08, 49), np.linspace(-.68, .68, 49)); r = np.random.default_rng(5)
    body = np.interp(x, (-.42, -.1, .3, .75, .88, .99, 1.08), (.36, .345, .31, .32, .42, .41, .02)); wide = np.interp(x, (-.42, .3, 1.08), (.47, .44, .40))
    z = .018+body*np.exp(-(np.abs(y)/wide)**4.5)+.010*np.sin(x*17+y*9)*np.exp(-(y/.4)**2)+.008*np.sin(y*31+x*5)+r.normal(0, .0015, x.shape)
    edge = .02*np.sin(x*13)*np.sign(y)*(np.abs(y) > .60); m.grid(np.stack([x+.012*np.sin(y*14), y+edge, z], -1), 'Cloth', np.array(K.LINEN)*(.42, .36, .29), (0, 0, 1)); m.write('Blanket')


def build():
    torch(); hood(); blanket()


if __name__ == '__main__':
    build(); kit = json.loads((K.OUT/'kit.json').read_text()) | K.KIT; (K.OUT/'kit.json').write_text(json.dumps(kit)); print('CHECK', {n: k['triangles'] for n, k in K.KIT.items()})
