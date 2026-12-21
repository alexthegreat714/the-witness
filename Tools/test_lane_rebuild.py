"""Validate the fitted market lane on the CPU and the installed map on disk."""
from hashlib import sha256
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch
import json,subprocess,sys,tempfile

import numpy as np

from lane_rebuild import OUT, ROOT, HOUSES, SUB, I0, I1, J0, J1, DX, DY, floor_height
import lane_surface


def mesh(f):
    d=f.read_bytes()
    n,t=map(int,np.frombuffer(d,'<u4',2))
    v=np.frombuffer(d,'<f4',n*8,8).reshape(-1,8)
    faces=np.frombuffer(d,'<u4',t*3,8+n*32).reshape(-1,3)
    assert faces.max()<n and np.isfinite(v).all()
    assert (v[:,5:]>=0).all() and (v[:,5:]<=1).all()
    triangles=v[faces,:3].astype('f8')
    nr=np.cross(triangles[:,1]-triangles[:,0],triangles[:,2]-triangles[:,0])
    assert np.min(np.linalg.norm(nr,axis=1))>.005
    if f.stem=='Wayside':
        assert (nr[:,2]<0).all()
        # Fragment skirts must pierce the actual new ground. Sampling
        # against the analytical legacy surface masks floating pebbles.
        ground=f.with_name('LaneGround.bin').read_bytes()
        n=int(np.frombuffer(ground,'<u4',1)[0])
        pts=np.frombuffer(ground,'<f4',8*n,8).reshape(-1,8).astype('f8')
        x,y,z=pts[:,:3].T
        i=np.rint(((x+6540)/DX-I0)*SUB).astype(int)
        j=np.rint(((y+5200)/DY-J0)*SUB).astype(int)
        H,W=(J1-J0)*SUB+1,(I1-I0)*SUB+1
        table=np.full((H,W),np.nan)
        keep=(i>=0)&(j>=0)&(i<W)&(j<H)
        table[j[keep],i[keep]]=z[keep]
        assert np.isfinite(table).all()
        x,y,z=v[:,:3].astype('f8').T
        a=((x+6540)/DX-I0)*SUB
        b=((y+5200)/DY-J0)*SUB
        inside=(a>=0)&(a<W-1)&(b>=0)&(b<H-1)
        i,j=a[inside].astype(int),b[inside].astype(int)
        a,b=a[inside]-i,b[inside]-j
        h=table[j,i]*(1-a-b)+table[j,i+1]*a+table[j+1,i]*b+np.maximum(0.,a+b-1.)*(
            table[j,i]+table[j+1,i+1]-table[j+1,i]-table[j,i+1])
        dz=z[inside]-h
        assert dz.min()>-.13 and dz.max()<3.4
        assert np.sum(dz<-.06)>14000 and np.sum(dz>.08)>14000
        print('PASS fitted positions for',len(dz),'stone and leaf vertices')
        return v
    edges=np.sort(np.concatenate([faces[:,[0,1]],faces[:,[0,2]],faces[:,[1,2]]]),axis=1)
    pairs,counts=np.unique(edges,axis=0,return_counts=True)
    if f.stem=='LaneGround':
        assert len(counts[counts==1])==(160+174)*2 and counts.max()==2
        assert (nr[:,2]<0).all()
        steepness=np.max(np.linalg.norm(nr[:,:2],axis=1)/-nr[:,2])
        assert steepness<.3
        assert abs(-nr[:,2].sum(dtype='f8')*.5-9300*10400)<1
        near=v[(abs(v[:,1])<240)&(v[:,0]<1000)]
        d=near[:,2]-np.array([floor_height(x,y) for x,y in near[:,:2].tolist()])
        assert np.max(abs(d))<1.09 and np.std(d)>.24 and abs(d[abs(near[:,1])>=160]).max()<.50
        print('PASS original perimeter, stitched road and %.3f maximum slope'%steepness)
    else:
        assert (counts==2).all(),f
        # Winding must oppose across every edge, including on stones on
        # the other side of the road. The cut material is single-sided.
        starts=np.concatenate([faces[:,k] for k in (0,1,2)]).astype('i8')
        ends=np.concatenate([faces[:,k] for k in (1,2,0)]).astype('i8')
        assert np.array_equal(np.sort(starts*n+ends),np.sort(ends*n+starts))
        tex=v[faces,3:5]
        u,vv=tex[:,1]-tex[:,0],tex[:,2]-tex[:,0]
        assert np.min(abs(u[:,0]*vv[:,1]-u[:,1]*vv[:,0]))>1.e-7
        for x,y,w,z,h in HOUSES:
            wall=v[(abs(v[:,1]-y)<44)&(abs(v[:,0]-x)<w/2+4)]
            assert len(wall)>450
            gap=wall[(abs(wall[:,0]-(x-.17*w))<66)&(wall[:,2]<z+230)]
            assert len(gap)==0,(f,x,y,len(gap))
            if f.stem=='StoneCourse':
                assert not ((abs(wall[:,0]-(x+.29*w))<42)&
                            (wall[:,2]>z+149)&(wall[:,2]<z+228)).any()
        print('PASS',f.stem,t,'closed triangles, 11 door and window openings')
    return v


def bindings():
    enum=type('Enum',(),{'__getattr__':lambda self,k:k})()
    pin=SimpleNamespace(set_editor_property=lambda k,v:None)
    def load(path):
        assert (ROOT/'Unreal/Content'/(path[6:]+'.uasset')).exists()
        return path
    u=SimpleNamespace(CustomInput=lambda:pin,load_asset=load,MaterialSamplerType=enum,
                      CustomMaterialOutputType=enum,MaterialDomain=enum,BlendMode=enum)
    def tag(n):return 'float'+(str(n) if n>1 else '')
    expressions=[]
    with patch.dict(sys.modules,unreal=u):
        for key in ('CutStone','Runoff','Damp'):
            props={}
            emitted=[]
            def node(what,x,y,**kw):
                n={'TextureCoordinate':2,'Constant':1}.get(what,3)
                if what=='Custom':
                    n=int(kw['output_type'][-1])
                    obj=SimpleNamespace(code=kw['code'],args={},n=n)
                    emitted.append(obj)
                    return obj
                return SimpleNamespace(n=n)
            def link(a,b,k):
                if k=='UVs':assert a.n==2
                else:b.args[k]=a.n
            def prop(a,k):
                assert k not in props
                props[k]=a.n
            lane_surface.graph(key,pin,node,link,prop,None,node('VertexColor',0,0))
            assert props['BASE_COLOR']==3 and props['ROUGHNESS']==1
            if key=='CutStone':assert props['NORMAL']==3 and props['AMBIENT_OCCLUSION']==1
            else:assert props['OPACITY']==1
            for i,o in enumerate(emitted):
                sig=', '.join(tag(n)+' '+k for k,n in o.args.items())
                expressions.append(f'{tag(o.n)} {key}{i}({sig}) {{ {o.code} }}')
    dxc=sorted(Path('C:/Program Files (x86)/Windows Kits/10/bin').glob('*/x64/dxc.exe'))
    if dxc:
        with tempfile.TemporaryDirectory() as folder:
            f=Path(folder)/'check.hlsl'
            f.write_text('\n'.join(expressions)+'\nfloat4 main():SV_Target {return 0;}')
            subprocess.run([dxc[-1],'-T','ps_6_0','-WX','-Fo',f.with_suffix('.dxil'),f],check=True)
        print('PASS all three material graphs and',len(expressions),'DXC expressions')
    else:print('No DXC found, compiled graph wiring only')


def inspect():
    manifest=json.loads((OUT/'manifest.json').read_text())
    for k,h in manifest.items():
        p=OUT/(k if k.endswith('.png') else k+'.bin')
        assert sha256(p.read_bytes()).hexdigest()==h
        if p.suffix=='.bin':mesh(p)
    bindings()
    if '--installed' in sys.argv:
        content=ROOT/'Unreal/Content/FirstCatch'
        level=(content/'Kinneret.umap').read_bytes()
        for k,h in manifest.items():
            if k.endswith('.png'):
                assert sha256((ROOT/'ArtSource/MarketRoad'/k).read_bytes()).hexdigest()==h
            else:
                name='SM_'+k+'_'+h[:12]
                assert name.encode() in level and (content/'MarketRoad/Meshes'/(name+'.uasset')).is_file()
        for k in ('Damp','Runoff','CutStone'):
            assert ('M_'+k).encode() in level
            mat=(content/'MarketRoad/Surfaces'/('M_'+k+'.uasset')).read_bytes()
            assert (b'MD_DeferredDecal' in mat)==(k!='CutStone')
        for i,_ in enumerate(lane_surface.decals()):assert ('Market surface %02d'%i).encode() in level
        print('PASS saved level, surface and decal references')


if __name__=='__main__':inspect()
