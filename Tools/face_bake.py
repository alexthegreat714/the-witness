"""Build local-space expression bases for the MPFB cast without editing the map."""
from pathlib import Path
import pickle
import numpy as np
import villagers as v
import market_people as m
from scipy.spatial import cKDTree
folder=Path(__file__).parent/'baked'
result={}
def face(i,market,name,geom):
    style=m.STYLES[i] if market else i
    size=m.SIZES[i] if market else v.ROSTER[i][3]
    xyz,eyes,ed,brows,bd=v.identity(style)
    (verts,uv,color,f),old=geom
    p=np.array(verts)
    tint=np.array(color)
    key=name.split('_')[-1]
    data=np.zeros((len(p),7,2))
    channels=data.reshape(len(p),14)
    if not market:channels[:,:6]=np.asarray(old[:3]).transpose(1,0,2).reshape(len(p),6)
    ids=v.HEAD[0]
    neutral=xyz[ids]
    def morph(t):return v.target(t)[:,[2,0,1]]*10.5
    brow=morph('eyebrows-left-up')+morph('eyebrows-right-up')
    if key==v.SKINS[style]:
        # Fit the actual bind transform, including the base pose of each head.
        a,_,bt=np.linalg.svd((neutral-neutral.mean(0)).T@(p-p.mean(0)))
        R=a@bt
        assert np.linalg.det(R)>.99
        # Return the lips to rest. Keep identity detail from the original model.
        jaw=morph('mouth-open')[ids]
        split=morph('mouth-parling')[ids]
        corner=morph('mouth-corner-puller')[ids]
        if market:
            p=np.array([m.shape(i,q) for q in neutral])*size
        else:
            amount=.082 if v.ROSTER[i][4]=='talk' else .014
            p-=((jaw+2*split)*amount+corner*.075)@R*size
        channels[:,6:9]=(.365*jaw+.83*split)@R*size
        channels[:,9:12]=corner@R*size
        channels[:,12]=brow[ids,2]*size
        x,y,z=neutral.T
        lip=xyz[520]
        channels[:,13]=np.exp(-.49*(z-lip[2])**2-.14*y*y)*np.clip((x-8)/2,0,1)
        if market:
            # Fade occlusion at the lip and shade the upper arch separately.
            depth=lip[0]+.36-x-.105*y*y
            channels[:,0]=np.clip((depth+.13)*2,0,1)*np.clip((3.-abs(y))*2,0,1)*np.clip((1.6-abs(z-lip[2]))*2,0,1)
            channels[:,1]=np.clip((lip[2]+.28-z)*6,0,1)*np.clip((z-lip[2]+.45)*5,0,1)*np.clip((2.-abs(y))*3,0,1)*(jaw[:,2]>-1)
            channels[:,2]=np.exp(-.38*(z-16)**2-.13*(abs(y)-3.2)**2)*np.clip((x-5)/3,0,1)
            if i==1:p[:,0]+=.11*channels[:,2]
        blink=morph('eye-left-closure')+morph('eye-right-closure')
        tint=np.clip(128/255+blink[ids]@R*size/3,0,1)
        mouths[i,market]=(p,channels)
    elif key=='Brow':
        weights=v.attachment('eyebrow001')[0]
        offset=(brow[weights[:,:3].astype(int)]*weights[:,3:6,None]).sum(axis=1)
        channels[:,12]=offset[bd[0],2]*size
        if market:p=np.array([m.shape(i,q) for q in brows[bd[0]]])*size
    elif key=='Iris' and market:
        p=np.array([m.shape(i,q) for q in eyes[ed[0]]])*size
        p[:,0]-=.03
        for side in [-1,1]:
            mask=p[:,1]*side>0
            q=p[mask]-p[mask].mean(0)
            channels[mask,:3]=np.cross([0,0,1],q)
            channels[mask,3:6]=np.cross([0,-1,0],q)
    elif key=='Skin' and market:
        if i in (2,3):
            low=p[:,2]/size-141
            center=np.clip((3.3-abs(p[:,1])/size)*1.5,0,1)*np.clip((p[:,0]/size-12)*1.5,0,1)
            p[:,2]+=(9.63-low).clip(0,1.95)*center*np.clip((low-6.45)*2,0,1)*.86
        # Transport the beard roots with the jaw. Keep the hair mass together.
        skin,offsets=mouths[i,market]
        dist,index=cKDTree(skin).query(p)
        channels[:,6:12]=offsets[index,6:12]*np.clip((4-dist[:,None])/3,0,1)
    elif key=='Cloth':
        x,y,z=(p/size).T
        p[:,2]-=size*np.clip((z-129)/11,0,1)*np.clip((13-abs(y))/7,0,1)*5
    assert np.isfinite(data).all()
    return (p.tolist(),uv,tint.tolist(),f),data.transpose(1,0,2).tolist()
mouths={}
def main():
    with (folder/'market_people.bin').open('rb') as inp:shop=pickle.load(inp)
    for market in (True,False):
        for i in range(5 if market else 7):
            if market:sections=shop['MarketNPC%d_Head'%i]
            else:
                with (folder/('resident%d.bin'%i)).open('rb') as inp:sections=pickle.load(inp)
            for key in ([v.SKINS[m.STYLES[i]],'Iris','Brow','Skin'] if market else [v.SKINS[i],'Brow']):
                section=key if market else 'Face_'+key
                label=('Market%d_' if market else 'Resident%d_')%i+key
                result[label]=face(i,market,section,sections[section])
            if market:result['Mantle%d_Cloth'%i]=face(i,True,'Cloth',shop['MarketNPC%d_Body'%i]['Cloth'])
    assert len(result)==39
    with (folder/'dialogue_faces.bin').open('wb') as f:pickle.dump(result,f,protocol=4)
    print(len(result),'facial sections',sum(len(d[0][0]) for d in result.values()),'vertices')
if __name__=='__main__':main()
