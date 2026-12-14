"""Retarget planar FreeMoCap movement timing to a bounded 20 s character lean."""
from pathlib import Path
import numpy as np
folder=Path(__file__).resolve().parents[2]/'ArtSource/RigLab/Movement'
raw=np.loadtxt(folder/'body_trajectories.csv',delimiter=',').reshape(529,39,3)
assert np.isfinite(raw).all() and not raw[:,:,2].any()
# Omit the strong pivot/tracking discontinuities at the start, ~120, ~185,
# ~330, and end. Retime low-amplitude intervals to suit the idle animation.
p=np.vstack([raw[58:107],raw[222:310],raw[370:464]])[:,:,:2]
chest=(p[:,11]+p[:,12])/2
hips=(p[:,23]+p[:,24])/2
axis=(chest-hips).mean(0)
axis/=np.linalg.norm(axis)
right=np.array([-axis[1],axis[0]])
assert ((p[:,12]-p[:,11])@right).mean()>0
# The source is planar. Front-back is a proxy derived from the projected
# nose/shoulder distance. Preserve timing but redirect amplitude to cm.
signal=np.column_stack(((p[:,0]-chest)@axis,(chest-hips)@right))
segments=[]
for section in np.split(signal,[49,137]):
    centered=section-np.median(section,axis=0)
    centered*=np.minimum(1,np.minimum(np.arange(len(section)),np.arange(len(section))[::-1])/10)[:,None]
    segments.append(centered)
signal=np.vstack(segments)
loop=np.column_stack([np.interp(np.arange(400)*len(signal)/400,np.arange(len(signal)),s,period=len(signal)) for s in signal.T])
weights=np.exp(-.5*(np.arange(-15,16)/5)**2)
curve=sum(np.roll(loop,i-15,axis=0)*w for i,w in enumerate(weights/weights.sum()))
curve-=curve.mean(0)
curve=np.tanh(curve/np.percentile(abs(curve),90,axis=0))*[1.10,1.75]
assert np.max(abs(curve-np.roll(curve,1,axis=0))) < .65
out=folder/'Sway.inl'
notice='/*\nAdapted from FreeMoCap video1 body_trajectories.csv.\n'+(folder/'LICENSE').read_text().strip()+'\n*/\n'
with out.open('w') as f:
    f.write(notice)
    f.write('// 20 Hz loop, local +X forward proxy and +Y right lean in cm.\n')
    f.write('static constexpr float SwayFrames[][2] = {\n')
    for x,y in curve:
        f.write('    {% .5ff,% .5ff},\n'%(x,y))
    f.write('};\n')
print(curve.shape,curve.min(0),curve.max(0),curve[0]-curve[-1])
