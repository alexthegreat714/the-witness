"""Check the saved sky assets and optionally a --clouds real gameplay capture."""
from pathlib import Path
import argparse
import subprocess
import numpy as np
from PIL import Image

root=Path(__file__).resolve().parents[1]
scene=root/'Unreal/Content/FirstCatch'

def assets():
    level=(scene/'Kinneret.umap').read_bytes()
    for name in (b'VolumetricCloud', b'M_Cumulus', b'SM_Person6_', b'M_Lake'):
        assert name in level, name
    mat=(scene/'Sky/Surfaces/M_Cumulus.uasset').read_bytes()
    assert b'bUsedWithVolumetricCloud' in mat, 'Volume shader missing cloud usage'
    assert b'WindMetresPerSecond' in mat and b'OpticalDensity' in mat
    assert b'EdgeTurbulence' in mat and b'FBanks' in mat
    assert (scene/'Sky/Maps/Cumulus.uasset').stat().st_size>100000
    with Image.open(root/'ArtSource/Sky/Cumulus.png') as image:
        assert image.size==(2048,1024) and image.mode=='RGB'
        density=np.asarray(image).reshape(8,128,16,128,3).transpose(0,2,1,3,4).reshape(128,128,128,3)
    for channel in range(3):
        d=density[...,channel]
        assert .012<np.mean(d>40)<.27 and d.max()>230
        for axis in range(3):
            assert d.take((0,-1),axis=axis).max()<10, 'Tiles must meet in clear air'
    assert np.max(abs(np.corrcoef(density.reshape(-1,3).T)-np.eye(3)))<.95
    print('Kinneret, material and three independent density channels checked')

def video(out):
    log=(out/'session.log').read_text(errors='replace')
    for k in ('LoadMap(/Game/FirstCatch/Kinneret)','WITNESS lake active hull=5','WITNESS posture parts=42'):
        assert k in log,k
    for k in ('Failed to compile Material','[SM6]','Failed to load /Game','Fatal error:', 'Assertion failed:', 'missing texture', 'Ensure condition failed:'):
        assert k.lower() not in log.lower(),k
    frames=sorted(out.glob('view*.png'))
    assert len(frames)==288
    for path in frames:
        with Image.open(path) as im:
            if im.convert('L').resize((1,1)).getpixel((0,0))<16:
                raise AssertionError('Dark or black scene frame '+path.name)
    def sky(i):
        with Image.open(out/f'view{i:04d}.png') as frame:
            assert frame.size==(1280,720)
            return np.array(frame.convert('L'),dtype='f')
    a,b=sky(79),sky(169)
    # Compare inside the masts during the stationary portion. Use the ridge
    # as a control against apparent motion due to the camera changing angle.
    def displacement(y1,y2):
        # Remove the broad sky gradient so a uniform exposure shift cannot
        # register as wind. Use one-pixel increments in either direction.
        def sample(buf,x):
            p=buf[y1:y2,265+x:951+x]
            return p-p.mean(axis=1,keepdims=True)
        start=sample(a,0)
        errors=np.array([np.mean((sample(b,x)-start)**2) for x in range(-18,19)])
        return float(start.std()),int(np.argmin(errors))-18,round(float(np.sqrt(errors[18])),2)
    sky_std,drift,diff=displacement(40,242)
    _,ridge,_=displacement(310,333)
    print('Sky luma std %.2f, sky drift %d px, RMS change %.2f, ridge drift %d px over 3.75s'%(sky_std,drift,diff,ridge))
    assert sky_std>2. and drift>0 and diff>1. and ridge==0
    clip=out/'Witness-gameplay.mp4'
    subprocess.run(['ffmpeg','-v','error','-xerror','-hwaccel','none','-threads','3','-i',str(clip),'-f','null','-'],check=True)
    print('Decoded',clip,clip.stat().st_size)

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--video',type=Path,help='Folder of an encoded --clouds run')
    args=parser.parse_args()
    assets()
    if args.video:video(args.video)
