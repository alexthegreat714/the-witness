"""Rebuild Capernaum's joint tracks from verified CMU Graphics Lab captures.

Run with Python, NumPy and SciPy. Download only the selected fixed-revision
BVH files to the ignored local cache when they are missing.
"""
from pathlib import Path
import hashlib
import urllib.request
import json
import numpy as np
from scipy.spatial.transform import Rotation
from scipy.ndimage import gaussian_filter1d
from scipy.signal import resample_poly


ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT/'Unreal/Saved/StreetMotion'
HEADER = ROOT/'Unreal/Source/Witness/StreetClips.h'
INDEX = ROOT/'ArtSource/RigLab/Movement/street.json'
TRACK = ROOT/'Tools/baked/street_clips.npz'
JOINTS = ('Pelvis Spine Chest Neck Head Nose LShoulder LElbow LWrist LHand '
          'RShoulder RElbow RWrist RHand LHip LKnee LAnkle LToe RHip RKnee RAnkle RToe').split()
RATE = 24
SOURCE_RATE = 120


def fetch(meta, directory=CACHE):
    directory.mkdir(parents=True, exist_ok=True)
    key = meta['take']
    path = directory/(key+'.bvh')
    if path.exists():
        data = path.read_bytes()
    else:
        with urllib.request.urlopen(meta['url'], timeout=45) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != meta['sha256']:
        raise ValueError('Digest mismatch for '+str(path))
    if not path.exists():
        path.write_bytes(data)
    return data


def read_bvh(data):
    """Convert intrinsic BVH channels to 3D joint trajectories in world space."""
    structure, motion = data.decode('ascii').split('MOTION')
    stack, names, offsets, parents = [], [], [], []
    for line in structure.splitlines():
        row = line.split()
        if not row:
            continue
        if row[0] in ('ROOT', 'JOINT', 'End'):
            if row[0] == 'End':
                stack.append(None)
            else:
                names.append(row[1])
                parents.append(stack[-1] if stack else None)
                stack.append(row[1])
        elif row[0] == '}':
            stack.pop()
        elif row[0] == 'OFFSET' and stack[-1]:
            offsets.append(np.array(row[1:], float))
        elif row[0] == 'CHANNELS':
            assert row[-3:] == ['Zrotation','Yrotation','Xrotation']
            if row[1]=='6':
                assert row[2:5] == ['Xposition','Yposition','Zposition']
    frame_line, time_line, values = motion.strip().split('\n', 2)
    frame_count = int(frame_line.split(':')[-1])
    assert abs(float(time_line.split(':')[-1])*SOURCE_RATE-1.) < .001
    # Frame zero is a synthetic T pose added by the BVH converter.
    samples = np.fromstring(values,sep=' ').reshape(frame_count, 3*len(names)+3)[1:]
    rotations = Rotation.from_euler('ZYX', samples[:,3:].reshape(-1,3), degrees=True)
    matrices = rotations.as_matrix().reshape(len(samples),len(names),3,3)
    world, axes = {}, {}
    for i,(name,parent) in enumerate(zip(names,parents)):
        if parent is None:
            world[name] = samples[:,:3]
            axes[name] = matrices[:,i]
        else:
            world[name] = world[parent] + axes[parent]@offsets[i]
            axes[name] = axes[parent]@matrices[:,i]
    # Normalize proportions to 44.5cm thigh + 42.5cm shin. Keep each
    # actor's relative shoulder width, reach and head movement intact.
    leg = sum(np.linalg.norm(offsets[names.index(part)])
              for part in ('LeftLeg','LeftFoot','RightLeg','RightFoot'))*.5
    scale = 87./leg
    world = {k:v[:,[2,0,1]]*[scale,-scale,scale] for k,v in world.items()}
    up = axes['Head'][:,[2,0,1],1]*[1,-1,1]
    look = axes['Head'][:,[2,0,1],2]*[1,-1,1]
    # Head and nose are virtual aim landmarks on the head bone. The source
    # has no face or hand articulation. Retain wrist-to-metacarpal direction.
    head = world['Head'] + up*7.
    points = [world['Hips'],world['Spine'],world['Spine1'],world['Neck1'],head,head+10.*look]
    for side in ('Left','Right'):
        hand = world[side+'Hand']
        points.extend([world[side+'Arm'], world[side+'ForeArm'],hand,
                       hand+2.4*(world[side+'HandIndex1']-hand)])
    for side in ('Left','Right'):
        points.extend(world[side+part] for part in ('UpLeg','Leg','Foot','ToeBase'))
    return np.stack(points,axis=1)


def localize(raw, kind):
    """Separate actor trajectory from local posture, including foot support."""
    pose = resample_poly(raw, RATE, SOURCE_RATE, axis=0, padtype='line')
    p = pose[:,0,:2].copy()
    low = np.minimum(pose[:,16,2],pose[:,20,2])
    pose[:,:,2] -= np.percentile(low,4.)-7.3
    across = pose[:,18,:2]-pose[:,14,:2]
    angle = np.unwrap(np.arctan2(-across[:,0],across[:,1]))
    yaw = gaussian_filter1d(angle, RATE*.19, mode='nearest')
    root = gaussian_filter1d(p,RATE*.21,axis=0,mode='nearest')
    if kind in ('Walk','Turn'):
        # Avoid start/end path shortening and preserve measured stride speed.
        for j in (0,-1):
            s = slice(0,12) if j==0 else slice(-12,None)
            weight = np.linspace(1.,0.,12)[:,None]
            root[s] += (p[j]-root[j])*(weight if j==0 else weight[::-1])
        if kind=='Walk':
            trail = p[-1]-p[0]
            heading = np.arctan2(trail[1], trail[0])
            heading += np.round((yaw.mean()-heading)/(2*np.pi))*2*np.pi
            yaw[:] = heading
    else:
        yaw[:] = np.median(yaw)
        root[:] = np.median(p,axis=0)
    def local2(x,y,a):
        c,s = np.cos(a),np.sin(a)
        return np.stack([c*x+s*y,-s*x+c*y],axis=-1)
    rel = pose[:,:,:2]-root[:,None]
    pose[:,:,:2] = local2(rel[:,:,0],rel[:,:,1],yaw[:,None])
    delta = root-root[0]
    path = local2(delta[:,0],delta[:,1],yaw[0])
    yaw = yaw-yaw[0]
    speed = np.linalg.norm(np.gradient(path,axis=0),axis=-1)*RATE
    turn = np.gradient(yaw)*RATE
    return pose,np.column_stack([path,yaw,speed,turn])


def bake():
    clips = json.loads(INDEX.read_text())['takes']
    samples, movement, table, lines = [],[],[],[]
    first = 0
    for meta in clips:
        raw = read_bvh(fetch(meta))
        start = int(round(SOURCE_RATE*meta['start']))
        stop = len(raw) if meta['end'] is None else int(round(SOURCE_RATE*meta['end']))
        pose,root = localize(raw[start:stop],meta['kind'])
        count = len(pose)
        quant = np.rint(np.column_stack([pose.reshape(count,-1)*100.,root*[10.,10.,1000.,10.,1000.]]))
        assert np.isfinite(quant).all() and abs(quant).max()<32767
        samples.append(pose)
        movement.append(root)
        table.append(f'    {{{meta["kind"]},"{meta["name"]}",{first},{count}}}, // {meta["take"]}')
        for t in quant.astype('int16'):
            lines.append("    {{"+','.join(map(str,t[:-5]))+"},"+','.join(map(str,t[-5:]))+"},")
        first+=count
    combined='\n'.join(['// CMU Graphics Lab data. Generated by Tools/street_mocap.py.',
                       'inline constexpr FClip Clips[]={',*table,'};',
                       'inline constexpr FEncoded Frames[]={',*lines,'};',''])
    dest = HEADER.with_name('StreetClipData.inl')
    tmp = dest.with_suffix('.tmp')
    tmp.write_text(combined,encoding='ascii')
    tmp.replace(dest)
    TRACK.parent.mkdir(exist_ok=True,parents=True)
    np.savez_compressed(TRACK,joints=np.array(JOINTS),pose=np.concatenate(samples),
                        root=np.concatenate(movement),counts=np.array(list(map(len,samples))),
                        names=np.array([c['name'] for c in clips]),kinds=np.array([c['kind'] for c in clips]))
    print(f'{len(clips)} clips, {first} frames, {first/RATE:.2f} seconds')


if __name__=='__main__':
    bake()
