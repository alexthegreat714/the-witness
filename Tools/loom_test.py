"""Offline wardrobe regression. Run after loom.py with CPython and NumPy."""
from math import pi, sin
from pathlib import Path
import pickle
import shutil
import subprocess
import tempfile

import numpy as np

import loom
import loom_yarn as y


def compile_nodes():
    sdk = Path('C:/Program Files (x86)/Windows Kits/10/bin')
    compilers = sorted(sdk.glob('*/x64/dxc.exe'))
    dxc = compilers[-1] if compilers else shutil.which('dxc')
    if not dxc:
        print('DXC unavailable. Skipped expression syntax check.')
        return
    with tempfile.TemporaryDirectory() as work:
        source = Path(work) / 'verify.hlsl'
        source.write_text(
            'float3 pigment(float3 Yarn,float3 Tint,float3 Nap,float2 Coord,float3 Bind){'
            + y.PIGMENT + '}\nfloat3 relief(float3 Detail,float3 Nap){'
            + y.RELIEF + '}\nfloat rough(float3 Yarn){'
            + y.ROUGH + '}\nfloat3 shift(float3 Bind,float Seconds,float LeftLift,float RightLift,float Swing){'
            + y.SHIFT + '}')
        subprocess.run([str(dxc), '-T', 'lib_6_3', '-Fo', str(source.with_suffix('.bin')), str(source)], check=True)
    print('DXC checked four spun linen expressions.')


def check_movement(p, f):
    # Sweep a full walk at the same extremes as Errands.inl. This checks
    # displacement of the tunic hem and that the waist never breaks free.
    z = p[:,2]
    across = p[:,1]
    def falloff(lo, hi):
        a = np.clip((z-lo)/(hi-lo), 0., 1.)
        return 1. - a*a*(3. - 2.*a)
    hem = falloff(37., 88.)
    side = np.clip(across/15., -1., 1.)
    weight = .8 * falloff(12., 76.)
    for frame in range(16):
        t = 1. - abs(1. - frame / 8.)
        seconds = 1.41 + .06 * frame
        swing = 23. - 52. * t
        lift = 7. * sin(pi*t)**2 * (.5 + (.5 if frame >= 8 else -.5)*side)
        flutter = np.sin(seconds*1.23+across*.065+.061*z)+.38*np.sin(seconds*2.13-.22*across)
        step = np.stack([
            side*swing*weight + hem*.39*np.sin(.063*z+seconds*1.96),
            .58*hem*flutter + .048*swing*hem, .4*weight*lift], axis=1)
        assert np.abs(step[z>=88.]).max() == 0.
        assert np.linalg.norm(step,axis=1).max() < 24.
        a,b,c = (p+step)[f].transpose(1,0,2)
        assert np.linalg.norm(np.cross(b-a,c-a),axis=1).min() > 1.e-6


def check_sleeve(label,i,p,parts):
    # Compare each arm to its own sleeve around the authored shoulder pivot.
    from scipy.interpolate import LinearNDInterpolator
    import market_people as m
    k=0 if label.endswith('_ArmL_Cloth') else 1
    joints=m.rig(i)[0]
    shoulder=np.asarray(joints[k+3])
    axis=np.asarray(joints[k+5])-shoulder
    axis/=np.linalg.norm(axis)
    normal=np.cross(axis,[0,1,0])
    normal/=np.linalg.norm(normal)
    tangent=np.cross(axis,normal)
    def axial(vertices):
        d=vertices/m.SIZES[i]-shoulder
        return d@axis,np.arctan2(d@tangent,d@normal),np.hypot(d@normal,d@tangent)
    length,angle,radius=axial(p)
    mask=length>0.
    # Repeat around the angular seam, from -3pi to 3pi.
    s=np.tile(length[mask],3)
    a=np.concatenate([angle[mask]+turn for turn in [-2*pi,0.,2*pi]])
    sleeve=LinearNDInterpolator(np.column_stack((s,a)),np.tile(radius[mask],3))
    skin=np.asarray(next(v[0][0] for key,v in parts.items() if key!='Cloth'))
    s,a,r=axial(skin)
    gap=np.nanmin(sleeve(s,a)-r)
    assert gap>.25,(label,gap)
    return gap


def main():
    with loom.BANK.open('rb') as stream:
        wardrobe = pickle.load(stream)
    with (loom.BANK.parent/'market_people.bin').open('rb') as stream:
        original = pickle.load(stream)
    assert set(wardrobe) == {tag+'_Cloth' for tag,parts in original.items() if 'Cloth' in parts}
    count = 0
    sleeves=[]
    for label,(i,key,mesh) in wardrobe.items():
        slot = 'Head' if key=='Veil' else key
        assert label == f'MarketNPC{i}_{slot}_Cloth'
        p,t,c,f = map(np.asarray,mesh)
        assert p.shape == c.shape == (len(t),3) and t.shape[1]==2
        assert np.isfinite(p).all() and np.isfinite(t).all()
        assert c.min()>=0 and c.max()<=1
        assert f.min()>=0 and f.max()<len(p)
        a,b,d = p[f].transpose(1,0,2)
        assert np.linalg.norm(np.cross(b-a,d-a),axis=1).min() > 1.e-6
        count += len(f)
        if key=='Root':
            body = np.asarray(wardrobe[f'MarketNPC{i}_Body_Cloth'][2][0])
            assert p[-145:,2].min() > body[:145,2].max()
            check_movement(p,f)
        elif key in ('ArmR','ArmL'):
            sleeves.append(check_sleeve(label,i,p,original[label[:-6]]))
    assert len(sleeves)==10
    print(f'Minimum radial clearance inside sleeves {min(sleeves)*10:.1f} mm.')
    print(f'Checked {len(wardrobe)} sections, {count} triangles and 16 walk phases for each tunic.')
    compile_nodes()


if __name__=='__main__':
    main()
