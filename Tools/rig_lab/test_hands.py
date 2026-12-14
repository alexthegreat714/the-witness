from pathlib import Path
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import villagers as cast
from rig_lab import hands

for sign in [1,-1]:
    pts,ids=cast.handspace(sign)[:2]
    p=pts[ids]
    chains=list(hands._bones(sign,pts,ids))
    phase=1.6-.24*sign
    q=hands.pose_fingers(p, sign, True, False, phase, pts, ids)
    relaxed=hands.pose_fingers(p, sign, False, True, phase, pts, ids)
    assert np.isfinite(q).all()
    assert np.linalg.norm(q[p[:,0]<0]-p[p[:,0]<0],axis=1).max() < .01
    assert np.array_equal(q[p[:,0]<-5],p[p[:,0]<-5])
    assert len(chains)==5 and all(len(bones)==3 for bones in chains)
    for digit,joints in zip(hands.DIGITS,chains):
        tip=joints[-1][1]
        k=np.linalg.norm(p-tip,axis=1).argmin()
        delta=np.linalg.norm(q[k]-relaxed[k])
        assert 1.0 < delta < 10, (sign,digit,delta)
        print(sign,digit,round(delta,2),'cm of fingertip travel')
    if sign==1:
        other=q.copy()
        other[:,2]*=-1
    else:
        # Both sides have independently painted weights and UV seam ordering.
        assert np.max(np.abs(np.sort(q,axis=0)-np.sort(other,axis=0))) < .18
print('30 finger joints OK')
