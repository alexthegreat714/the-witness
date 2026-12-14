"""Constrain branches toward light above the walls, keeping each leaf on its twig.
Bake static local-space positions so the deformed trunks have matching collision.
"""
from pathlib import Path
import numpy as np
import json,math,copy
from treegen_sites import sites
root=Path(__file__).resolve().parents[1]/'ArtSource/TreeGen/Export'
file=root/'models.json'
models=json.loads(file.read_text())
# The gable ends from harbor_land.architecture, with overhang, poles and wind
# allowance. Positive direction faces the water on the two front houses.
limits=[('Courtyard',1,709,383),('Netshade',1,664,346),('CourtyardGrove',-1,-854,332)]
def ease(t):
    t=np.clip(t,0,1)
    return t*t*(3-2*t)
def grow():
    for i,((key,direction,edge,top),(_,x,y,z,h,yaw)) in enumerate(zip(limits,sites())):
        base=models[key]
        result=copy.deepcopy(base)
        result.pop('sourceOnly',None)
        if i<2:base['sourceOnly']=True
        c,s=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        scale=h/result['height']
        for part in result['parts']:
            src=(root/(part['file']+'.bin')).read_bytes()
            n=part['verts']
            v=np.frombuffer(src,dtype='<f4',count=n*14,offset=8).reshape(n,14).copy()
            u,w,t=v[:,:3].copy().T*scale
            X=x+u*c-w*s
            Y=y+u*s+w*c
            Z=z+t
            clearance=direction*(X-edge)
            # Shoots that approach masonry turn up along it, then open out
            # above the roof. Use a continuous curve across wood and foliage.
            pressure=np.maximum(0,86-clearance)
            Z+=.48*pressure*ease((Z-55)/106)*ease((h+8-Z)/143)
            over=ease((Z-top-(59 if i<2 else 154))/93)
            bend=np.maximum(0,pressure-68*np.tanh(pressure/68))*(1-over)
            X+=direction*bend
            v[:,0]=((X-x)*c+(Y-y)*s)/scale
            v[:,1]=(-(X-x)*s+(Y-y)*c)/scale
            v[:,2]=(Z-z)/scale
            assert np.isfinite(v).all()
            idx=np.frombuffer(src,dtype='<u4',offset=8+n*56).reshape(-1,3)
            # Whole triangle check against the envelope, not just its vertices.
            bad=((X[idx]*direction).min(axis=1)<edge*direction)&(Z[idx].min(axis=1)<top)
            assert not bad.any(),(key,bad.sum())
            print(key,part['file'],'turned',np.sum(bend>.01),'vertices, clearance',round((direction*(X-edge))[Z<top].min(),2),'cm')
            part['file']+='Eaves'
            (root/(part['file']+'.bin')).write_bytes(src[:8]+v.tobytes()+src[8+n*56:])
        models[key+'Eaves']=result
    file.write_text(json.dumps(models,indent=2)+'\n')
if __name__=='__main__':grow()
