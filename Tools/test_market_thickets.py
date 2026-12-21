"""CPU regression tests for planted roots, fade silhouettes and shader functions.

python -B Tools/test_market_thickets.py
"""
from collections import defaultdict
from math import cos, sin, pi
from pathlib import Path
from hashlib import sha256
import json
import shutil
import subprocess
import tempfile

import numpy as np
from scipy.spatial import cKDTree

import market_thickets as beds
import market_thickets_install as material


def placements(rows):
    points=np.array([(x*.1,y*.1) for _,_,x,y,*_ in rows])
    dist=cKDTree(points).query(points,k=2)[0][:,1]
    assert dist.min()>=6.999
    assert (dist<27.).mean()>.8  # Tufts continue into colonies rather than isolated dots.
    assert (points[:,0]<-4000).sum()>90  # Beyond Rev 02's westernmost plant.
    # Reconstruct the same swing and yaw as FPlant::Placement. Test every foot
    # of every template on the original triangulation and with the new road's
    # worst-case relief. All stem edges must still be sunk when the wind stops.
    species=defaultdict(list)
    for k,tier,x,y,z,nx,ny,yaw,wide,tall in rows:
        species[k].append((.1*x,.1*y,.01*z,.001*nx,.001*ny,yaw*pi/1800.,wide*.01,tall*.01))
    highest=-10.
    for name,sites in species.items():
        for lod in range(3):
            v=np.array(beds.Crown(name,lod).v)
            feet=v[v[:,2]==0.]
            assert len(feet) and np.max(feet[:,4])==0.
            # Plane represented in two horizontal spanning axes. Swing local Z
            # to the ground normal using Rodrigues' shortest-arc formula.
            for x,y,z,dx,dy,a,w,h in sites:
                n=np.array([-dx,-dy,1.])
                n/=np.linalg.norm(n)
                p,q=n[:2]
                tilt=np.array([[0.,0.,p],[0.,0.,q],[-p,-q,0.]])
                orient=np.eye(3)+tilt+tilt@tilt/(1.+n[2])
                yaw=np.array([[cos(a),-sin(a),0.],[sin(a),cos(a),0.],[0.,0.,1.]])
                foot=feet[:,:3]@np.diag([w,w,h])@yaw.T@orient.T+(x,y,z)
                assert np.abs(foot[:,1]).min()>175.
                local=max(fz-beds.floor_height(fx,fy)+(.4 if abs(fy)<230 else 0.)
                          for fx,fy,fz in np.unique(foot.round(3),axis=0).tolist())
                highest=max(highest,local)
    assert highest<-.2,highest
    print('Checked transform and base contact for all three poses of',len(rows),'roots.',
          'Minimum burial at full road relief:',round(-highest,3),'cm')


def lane_contact(rows):
    # If the new high resolution lane has been baked, sample its actual
    # vertices. The authoring tool stitches its boundary to the original grid.
    path=beds.ROOT/'Unreal/Saved/MarketRoad/Rebuild/LaneGround.bin'
    if not path.is_file():
        print('No lane bake present. Tested the relief envelope instead.')
        return
    import lane_rebuild as lane
    raw=path.read_bytes()
    assert sha256(raw).hexdigest()==json.loads(path.with_name('manifest.json').read_text())['LaneGround']
    n,t=map(int,np.frombuffer(raw,'<u4',2))
    assert len(raw)==8+32*n+12*t
    xyz=np.frombuffer(raw,'<f4',8*n,8).reshape(n,8)[:,:3].astype(float)
    width=(lane.I1-lane.I0)*lane.SUB+1
    height=(lane.J1-lane.J0)*lane.SUB+1
    i=np.rint(((xyz[:,0]+6540)/lane.DX-lane.I0)*lane.SUB).astype(int)
    j=np.rint(((xyz[:,1]+5200)/lane.DY-lane.J0)*lane.SUB).astype(int)
    inside=(i>=0)&(i<width)&(j>=0)&(j<height)
    road=lane.Road.__new__(lane.Road)
    road.heights=np.full((height,width),np.nan)
    road.heights[j[inside],i[inside]]=xyz[inside,2]
    assert np.isfinite(road.heights).all()
    burial=np.array([road.height(x/10.,y/10.)-z/100. for _,_,x,y,z,*_ in rows])
    assert burial.min()>.5 and burial.max()<1.85
    print('New road surface covers every root between %.3f and %.3f cm.'%(burial.min(),burial.max()))


def shader_tests():
    dxc=sorted(Path('C:/Program Files (x86)/Windows Kits/10/bin').glob('*/x64/dxc.exe'))
    compiler=shutil.which('dxc') or (dxc[-1] if dxc else None)
    if not compiler:
        print('DXC unavailable. Skipping HLSL tests.')
        return
    with tempfile.TemporaryDirectory() as temp:
        for stage,code in {
            'ps':'float3 main(float3 Tint:COLOR, float3 Position:TEXCOORD0, float Seed:TEXCOORD1):SV_Target {'
                 +material.PIGMENT+'}',
            'vs':'float3 sway(float2 Bend,float Seed,float3 Position,float TimeSec){'
                 +material.BREEZE+'}\nfloat4 main(float3 P:POSITION,float2 UV:TEXCOORD0,float S:TEXCOORD1):SV_Position'
                 +'{return float4(P+sway(UV,S,P,.34),1.);}',
        }.items():
            src=Path(temp)/(stage+'.hlsl')
            src.write_text(code)
            subprocess.run([compiler,'-WX','-T',stage+'_6_0','-Fo',src.with_suffix('.dxil'),src],check=True)
    print('DXC verified pigment and root-pinned wind functions')


if __name__=='__main__':
    rows,manifest=beds.generate(verify=True)
    beds.test(rows,manifest)
    lane_contact(rows)
    placements(rows)
    shader_tests()
