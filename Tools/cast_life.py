"""Bake local MPFB hand poses with desktop Python. Install from Unreal Python."""
from pathlib import Path
import pickle
import sys

tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
bank=tools/'baked/cast_hands.bin'
destination='/Game/FirstCatch/Banks/Performance'

def bake():
    import numpy as np
    import villagers as v
    import market_people as m
    hands={}
    with m.BAKE.open('rb') as f:
        neutral=pickle.load(f)
    for person,style in enumerate(m.STYLES):
        joints,wrists,palms=m.rig(person)
        for side,sign in enumerate((-1,1)):
            slot='Fore'+('R' if side else 'L')
            skin=v.SKINS[style]
            data,_=neutral[f'MarketNPC{person}_{slot}'][skin]
            p,uv,color,tris=map(np.asarray,data)
            def delta(grip):
                with m.collect() as parts:
                    v.arm(style,sign,joints[3+side],joints[5+side],wrists[side],
                          m.LINEN[person],m.TRIM[person],v.SKIN[style],False,False,.2+person,grip)
                section=m.split_arm(parts['Hands_'+skin],joints[3+side],joints[5+side],wrists[side])[1]
                posed,_=m.pack(person,slot,skin,section)
                assert np.array_equal(tris,posed[-1]) and np.allclose(uv,posed[1])
                d=np.asarray(posed[0])-p
                distance=np.linalg.norm(d,axis=1)
                assert np.isfinite(d).all() and .5<distance.max()<12.
                assert (distance>0.001).sum()<len(p)*.88
                return d
            # A spread hand for showing a price, closed fingers around a load
            # and a pointing index. All three share the unaltered wrist seam.
            channels=np.zeros((len(p),14))
            for n,grip in enumerate(((.08,.08,.09,.12,.12),
                                      (.68,.75,.77,.79,.78),
                                      (.048,.57,.67,.74,.64))):
                channels[:,n*3:n*3+3]=delta(grip)
            hands[f'Grip{person}_{side}']=(skin,data,channels.reshape(-1,7,2).transpose(1,0,2).tolist())
    assert len(hands)==10
    with bank.open('wb') as f:
        pickle.dump(hands,f,protocol=4)
    print('Checked three poses for each of',len(hands),'hands, same UVs and topology.')

def curl(name,node,link,prop,vertex,custom,uv):
    import unreal as u
    inputs={'U'+str(i):uv(i+1) for i in range(5)}
    for i,key in enumerate(('Spread','Hold','Point')):
        inputs[key]=node('ScalarParameter',-1100,1420+i*150,parameter_name=key,
            use_custom_primitive_data=True,primitive_data_index=17+i,default_value=0.)
    delta=custom('Anatomical finger blends',"""
        return float3(U0.xy,U1.x)*Spread + float3(U1.y,U2.xy)*Hold + float3(U3.xy,U4.x)*Point;
        """,-555,714,**inputs)
    world=node('Transform',-215,713,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
               transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(delta,world,'')
    prop(world,'WORLD_POSITION_OFFSET')

def install():
    import unreal as u
    import galilee_build as b
    import galilee_materials as m
    import people_finish as look
    import face_install as face
    import footfall_materials as walk
    with bank.open('rb') as f:
        hands=pickle.load(f)
    def fingers(name,*args):
        old=m.folder
        try:
            m.folder=look.folder
            look.shader(name.removeprefix('Grip_'),*args,performance=curl)
        finally:m.folder=old
    saved=m.folder,m.src
    try:
        m.folder,m.src=look.folder,look.source
        for k in (*look.skin,'Iris','Brow','Cloth','Skin'):
            m.surface(k,None,look.shader)
        walk.install()
        m.folder=destination
        for k in (*look.skin,'Iris','Brow','Cloth','Skin'):
            m.surface(k,None,face.shader)
        for k in sorted({h[0] for h in hands.values()}):
            m.surface('Grip_'+k,None,fingers)
        for label,(skin,data,anim) in hands.items():
            mesh=b.mesh(label,data,destination+'/Meshes/SM_'+label+'_A',anim)
            material=u.load_asset(destination+'/Surfaces/M_Grip_'+skin)
            assert material,skin
            mesh.set_material(0,material)
            assert b.lib.save_loaded_asset(mesh,False)
        u.log('CHECK cast_life 10 articulated hands and 3 cast material sets')
    finally:m.folder,m.src=saved

if __name__=='__main__':
    if 'unreal' in sys.modules:install()
    else:bake()
