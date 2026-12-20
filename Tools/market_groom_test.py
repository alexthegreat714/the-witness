"""Offline checks of the active market grooms, their roots and motion channels."""
import pickle
import numpy as np
import groom
from market_groom_install import active_meshes,tools


def run():
    root=tools.parent/'Unreal/Content'
    paths=active_meshes()
    table=pickle.loads(groom.bank.read_bytes())
    assert set(paths)==set(table)
    triangles=vertices=weighted=0
    for name,((points,tex,pigment,faces),anim) in sorted(table.items()):
        assert (root/(paths[name].removeprefix('/Game/')+'.uasset')).is_file()
        p,uv,tint,f=map(np.asarray,(points,tex,pigment,faces))
        assert np.asarray(anim).shape==(5,len(p),2)
        tracks=np.asarray(anim).transpose(1,0,2).reshape(len(p),10)
        assert np.isfinite(np.column_stack((p,uv,tint,tracks))).all()
        assert uv.min()>=0 and uv.max()<=1 and tint.min()>=0 and tint.max()<=1
        assert f.min()>=0 and f.max()<len(p)
        assert p[:,2].min()>130 and p[:,2].max()<186
        brow=name.endswith('_Brow')
        number=int(name[len('MarketNPC')])
        base=uv[:,1]==0.
        assert np.all(tracks[base,8]==0.) and base.any()
        # Every triangle lives on exactly one guide. Within a strand the
        # barycentric expression offsets are constant, including the tips.
        fields=tracks[:,[0,1,2,3,4,5,6,7,9]]
        assert np.all(fields[f[:,0]]==fields[f[:,1]])
        assert np.all(fields[f[:,0]]==fields[f[:,2]])
        if brow:
            assert np.max(tracks[:,6])>.20 and np.max(tracks[:,8])==0.
        else:
            assert np.max(tracks[:,8])>.20
            if number>=2:
                jaw=np.linalg.norm(tracks[:,:3],axis=1)
                assert (jaw[base]>.025).sum()>900
                weighted+=np.count_nonzero(jaw[base]>.025)
        for jaw,roundness,smile,lift,tip in [(0,0,0,0,0),(.92,.15,-.25,.77,-.56),
            (.49,.85,.03,.59,.35),(.35,0.,.74,-.45,.49),(.06,.12,.11,.17,-.25)]:
            q=p+tracks[:,:3]*jaw+tracks[:,3:6]*(smile-.56*roundness)
            q[:,0]+=.57*tracks[:,7]*roundness
            q[:,2]+=tracks[:,6]*lift
            q[:,:2]+=tracks[:,8:9]*np.array([tip,.83*tip])
            a,b,c=q[f].transpose(1,0,2)
            area=np.linalg.norm(np.cross(b-a,c-a),axis=1)
            assert np.isfinite(q).all() and area.min()>1.e-8,(name,area.min())
        triangles+=len(f)
        vertices+=len(p)
        print(name,len(f),'triangles, roots pinned and all five sample poses passed')
    print(f'PASS {len(table)} sections, {triangles} triangles, {vertices} vertices, {weighted} weighted beard or stubble root vertices.')
    groom.check()


if __name__=='__main__':
    run()
