"""CPU contact and shelter bake from permanent Capernaum scene geometry.

Run with desktop Python. Values are occlusion and weather exposure, never
directional light. Movable tables, people, carts and mission props are excluded.
RGB = near contact, overhead shelter, low cover. Linear, two cm per texel.
"""
from pathlib import Path
import struct
import cv2
import numpy as np
import galilee_model as g
import lane_fragments
from strand_detail import floor_height

ART = Path(__file__).resolve().parents[1] / 'ArtSource'
PNG = ART / 'MarketRoad/ApronRough.png'
LEFT, TOP, WIDTH, HEIGHT = -6656, -1024, 4096, 1024


def fixed_geometry():
    # Replay the original village random stream, including the landscape
    # that precedes it. Do this offline, outside the level builder.
    g.R.seed(233)
    g.groups.clear()
    g.landscape()
    g.groups.clear()
    g.village()
    for key in ('Poles_Wood','Walls_Ashlar','Doors_Wood','Court_Ashlar',
                'Masonry_Ashlar','Pot_Mud','Canopy_Sail','Weave_Reed'):
        v, _, _, t = g.groups[key]
        assert len(v) and len(t), key
        yield np.asarray(v), np.asarray(t)
    g.groups.clear()
    # landing_props.build, fixed workbench and twine stool only.
    for x,y,z,w,d in [(54,139,83,113,53),(442,-193,65,64,52)]:
        for dx in (-1,1):
            for dy in (-1,1):
                g.tube('bench',(x+dx*w*.46,y+dy*d*.42,-5),
                       (x+dx*w*.41,y+dy*d*.4,z-1),4.4,3.8,n=10)
        g.box('bench',(x,y,z),(w,d,4.1))
    v, _, _, t = g.groups['bench']
    yield np.asarray(v), np.asarray(t)
    g.groups.clear()
    # Use the baked market meshes, including baskets, fire ring and jars.
    for path in sorted((ART/'Banks/Lane').glob('Lane_*.bin')):
        if path.stem == 'Lane_Garden':
            continue
        blob = path.read_bytes()
        n,t = struct.unpack_from('<II',blob)
        assert len(blob) == 8 + n*32 + t*12, path
        yield (np.frombuffer(blob,'<f4',n*8,8).reshape(-1,8)[:,:3],
               np.frombuffer(blob,'<u4',t*3,8+n*32).reshape(-1,3))


def bake():
    # Rasterize each triangle exactly once, clamping the *vertical* range
    # of long poles with a clip at ankle height. Projecting the whole pole
    # at the base would produce detached marks under inclined beams.
    cv2.setNumThreads(2)
    foot, low, roof = np.zeros((3,HEIGHT,WIDTH),np.uint8)
    for xyz, indices in fixed_geometry():
        pix = (xyz[:,:2] - (LEFT,TOP))*.5 - .5
        inside = ((pix > (-60,-60)) & (pix < (WIDTH+60,HEIGHT+60))).all(axis=1)
        indices = indices[inside[indices].any(axis=1)]
        z = xyz[:,2] - np.array([floor_height(x,y) for x,y in xyz[:,:2].tolist()])
        uv = np.rint(pix).astype('i')
        for face in uv[indices]:
            cv2.fillConvexPoly(roof,face,255)
        for face in uv[indices[z[indices].max(axis=1)<112]]:
            cv2.fillConvexPoly(low,face,255)
        levels = z[indices]
        for face in uv[indices[levels.max(axis=1)<=8]]:
            cv2.fillConvexPoly(foot,face,255)
        for tri in indices[(levels.min(axis=1)<=8)&(levels.max(axis=1)>8)]:
            clipped = []
            for i,j in zip(tri,tri[[1,2,0]]):
                if z[i]<=8:
                    clipped.append(pix[i])
                if (z[i]<=8)!=(z[j]<=8):
                    clipped.append(pix[i]+(pix[j]-pix[i])*((8-z[i])/(z[j]-z[i])))
            cv2.fillConvexPoly(foot,np.rint(clipped).astype('i'),255)

    # Ground chips get a smaller contact radius than a column or plinth.
    grit = np.zeros_like(foot)
    v, _, _, t = lane_fragments.generate(floor_height)
    uv = np.rint((np.asarray(v)[:,:2] - (LEFT,TOP))*.5 - .5).astype('i')
    for face in uv[t]:
        cv2.fillConvexPoly(grit,face,255)
    dist = cv2.distanceTransform(255-foot,cv2.DIST_L2,5)
    contact = .64*np.exp(-dist/1.7)+.36*np.exp(-dist/7.)
    contact = np.maximum(contact,cv2.GaussianBlur(grit,(5,5),.75)*(.59/255))
    shelter = cv2.GaussianBlur(roof,(0,0),27).astype('f')/255
    low = cv2.GaussianBlur(low,(0,0),9).astype('f')/255
    rgb = np.stack((contact,shelter,low),axis=-1)
    # Feather to zero at the atlas bounds and before reaching the beach.
    y,x = np.ogrid[:HEIGHT,:WIDTH]
    edge = np.minimum(np.minimum(x,WIDTH-230-x),np.minimum(y,HEIGHT-1-y))
    fade = np.clip((edge-8)/56,0,1)
    return np.rint(rgb*(255*fade[...,None])).astype('uint8')


if __name__ == '__main__':
    rgb = bake()
    PNG.parent.mkdir(parents=True,exist_ok=True)
    assert cv2.imwrite(str(PNG),rgb[:,:,::-1],[cv2.IMWRITE_PNG_COMPRESSION,6])
    print('Baked floor contacts',PNG,PNG.stat().st_size)
