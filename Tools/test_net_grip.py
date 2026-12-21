"""CPU check of the actual net-worker banks under Fourier and rib motion."""
import os
os.environ.setdefault('OPENBLAS_NUM_THREADS','1')
from math import sin,cos,tau
import numpy as np
from resident_joint_test import load, BAKED, shader_math, runtime_pivots, spine
import villagers as v
from rig_lab.hands import _bones
import net_grip as net

def test_grip():
    shader=shader_math()
    sample_axis=[]
    for sign in (-1,1):
        pts,ids,*_=v.handspace(sign)
        fingers=list(_bones(sign,pts,ids))
        for digit,index in zip((0,4),net.PADS):
            assert index in fingers[digit][-1][2]
        # Estimate the wrist and ulna from cross-sections upstream of the
        # fingers. Metacarpal roots come from the actual skin weights.
        root=pts[ids]
        arm=(root[:,0]<-14)&(root[:,0]>-19)
        wrist=np.abs(root[:,0])<1
        phalanx=np.mean([chain[0][0] for chain in fingers[:4]],0)
        palm=np.argsort(np.linalg.norm(root-phalanx,axis=1))[:36]
        sample_axis.append((arm,wrist,palm))
    max_bend=max_drift=max_closure=0.
    min_area=1.e9
    min_gap=10.
    frames=0
    for model in net.WORKERS:
        sections=load(BAKED/f'resident{model}.bin')
        x,y,h,scale,role=v.ROSTER[model]
        neck=runtime_pivots()[model]
        def unpack(name):
            (pos,uv,_,faces),values=sections[name]
            pos=np.array(pos,dtype=np.float32)
            # Account for the half-float precision of a default UE static mesh.
            anim=np.asarray(values,dtype=np.float16).astype(np.float32)
            return pos,anim.transpose(1,0,2).reshape(-1,4,3),np.asarray(uv)
        hands,ha,_=unpack('Hands_'+v.SKINS[model])
        body,ba,uv=unpack(v.body)
        first=np.flatnonzero(uv[:,1]>=2.)[0]-net.NET_VERTICES
        count=4*(net.SIDES+1)
        assert len(hands)==4596 and first>0
        faces=np.array(sections[v.body][0][3])
        faces=faces[(faces[:,0]>=first)&(faces[:,0]<first+net.NET_VERTICES)]-first
        assert faces.min()==0 and faces.max()==net.NET_VERTICES-1
        cloth=body[first:first+net.NET_VERTICES]
        weave=ba[first:first+net.NET_VERTICES]
        p=np.concatenate([hands,body[first:first+count]])
        moves=np.concatenate([ha,ba[first:first+count]])
        for j in range(96):
            phase=tau*j/96
            for amplitude in (0.,.27,.78,1.):
                reach=amplitude*np.array([sin(phase),cos(phase),sin(2*phase),cos(2*phase)])
                # Verify that moving strands keep their cross-section and the
                # knots at each drop line remain connected to its horizontal.
                mesh=cloth+np.einsum('ijk,j->ik',weave,reach)
                va,vb,vc=mesh[faces].transpose(1,0,2)
                area=np.linalg.norm(np.cross(vb-va,vc-va),axis=1)
                min_area=min(min_area,float(area.min()))
                rings=mesh.reshape(-1,net.SIDES+1,3)[:,:-1].mean(1)
                split=4+(net.COLS+1)*(net.ROWS+1)
                down=rings[4:split].reshape(net.COLS+1,net.ROWS+1,3)
                across=rings[split:].reshape(net.ROWS+1,net.COLS+1,3)
                assert np.linalg.norm(across-down.transpose(1,0,2),axis=2).max()<.01
                assert np.linalg.norm(rings[[1,3]]-across[0,[0,-1]],axis=1).max()<.01
                carry=amplitude*(spine(model,phase)-neck)
                controls=[*reach,*neck,*carry,.16,.08,cos(h),sin(h),0.,
                          2.6*sin(phase),1.35*cos(phase),.081*sin(phase),.054*cos(phase)]
                pose=np.einsum('ijk,j->ik',moves,reach)
                out=p+shader(p,pose,np.zeros_like(pose),controls)
                leaders=out[-count:].reshape(2,2,net.SIDES+1,3)[:,:,:-1].mean(2)
                for side,q in enumerate(out[:-count].reshape(2,-1,3)):
                    pads=q[list(net.PADS)]
                    gap=np.linalg.norm(pads[1]-pads[0])
                    min_gap=min(min_gap,gap)
                    max_closure=max(max_closure,gap)
                    drift=np.linalg.norm(leaders[side,0]-np.mean(pads,0))
                    max_drift=max(max_drift,drift)
                    arm,wrist,palm=(q[idx].mean(0) for idx in sample_axis[side])
                    def unit(x):
                        return x/np.linalg.norm(x)
                    bend=np.degrees(np.arccos(np.clip(unit(wrist-arm)@unit(palm-wrist),-1.,1.)))
                    max_bend=max(max_bend,bend)
                    frames+=1
    print(f'{frames} hand poses | peak contact offset {10*max_drift:.4f} mm | '
          f'pinch gap {10*min_gap:.2f}-{10*max_closure:.2f} mm | max bend {max_bend:.2f} degrees')
    print(f'Minimum projected twine triangle area {min_area*.5:.4f} cm^2')
    assert min_area>.15
    assert max_drift<.01 and min_gap>.4 and max_closure<.68 and max_bend<20.

if __name__=='__main__':
    test_grip()
