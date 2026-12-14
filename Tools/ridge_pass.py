"""Replace only the original four EastBank actors on a loaded Kinneret level.
Source maps and mesh buffers are built by ridge_source.py, offline.
"""
from pathlib import Path
from collections import defaultdict
from math import tau, sin, cos, atan2
from random import Random
from struct import iter_unpack
import galilee_model as g

ROOT=Path(__file__).resolve().parents[1]/'ArtSource/Ridge'
DST='/Game/FirstCatch/Finish/Ridge'
LABELS=('Terraces','Gorges','Bashan','Orchards')
WIDTH=2048
DEPTH=51

def read(key):
    raw=(ROOT/(key+'.bin')).read_bytes()
    assert len(raw)==16*(WIDTH+1)*(DEPTH+1)
    return list(iter_unpack('<4f',raw))

def terrain(data):
    pts,uv,colors,faces=[],[],[],[]
    for k,point in enumerate(data):
        j,i=divmod(k,WIDTH+1)
        pts.append(point[:3])
        uv.append(((2*i+.5)/4096,(5*j+.5)/256))
        colors.append((1,1,1))
        if j<DEPTH and i<WIDTH:
            d=k+WIDTH+1
            faces.extend(((k,k+1,d),(d,k+1,d+1)))
    return pts,uv,colors,faces

def details(bank):
    # Work in triangle coordinates so roots and walls meet the rendered ground.
    rng=Random(3506)
    r=rng.uniform
    group='Orchards'
    old=g.groups
    g.groups=defaultdict(lambda:([],[],[],[]))
    def point(col,row):
        u,v=int(col),int(row)
        f,g_=col-u,row-v
        base=u+v*(WIDTH+1)
        c,d=base+1,base+WIDTH+1
        if f+g_<=1:ids,wt=(base,c,d),(1-f-g_,f,g_)
        else:ids,wt=(d+1,c,d),(f+g_-1,1-g_,1-f)
        return tuple(sum(bank[l][n]*w for l,w in zip(ids,wt)) for n in range(4))
    def tree(x,y,z,sz,pine=False):
        w=sz*(r(.15,.22) if pine else r(.51,.83))
        h=sz*(1.91 if pine else 1.)
        vs,uv,colors,faces=g.groups[group]
        scale=r(.61,1.23)
        tone=(.017,.038,.019) if pine else rng.choice([(.043,.068,.025),(.038,.046,.02),(.024,.042,.012),(.061,.073,.037)])
        start=len(vs)
        shift=r(-.22,.22)*w
        n=5
        for j in range(2):
            for k in range(n):
                angle=tau*k/n
                a=cos(angle)*w
                b=sin(angle)*w
                s=(.57 if pine else .84) if j else .95
                s*=r(.82,1.16)
                vs.append((x+a*s+shift*j,y+b*s,z+h*((.55 if j else -.28)+r(-.095,.075))))
                uv.append((k/n,j*.75))
                colors.append(g.tint(tone,scale*(r(.84,1.3) if j else .36)))
                lo,hi=start+k,start+(k+1)%n
                if j:faces.append((lo+n,start+2*n,hi+n))
                else:faces.extend(((lo,lo+n,hi),(hi,lo+n,hi+n)))
        vs.append((x+shift,y,z+h))
        colors.append(g.tint(tone,scale*1.42))
        uv.append((.5,1.))
    try:
        for seed in range(1350):
            col=r(344,1702) if seed%5 else r(14,WIDTH-14)
            row=r(4.8,13.8) if seed%3 else r(10,26.)
            x,y,z,green=point(col,row)
            if z<-2 or (row>12 and green<r(.17,.81)):continue
            size=r(88,201)
            for _ in range(rng.randint(3,8)):
                x,y,z,_=point(col+r(-9,9),row+r(-2.5,2.5))
                if z>4:tree(x,y,z-17,size*r(.67,1.29),r(0,1)<.057)
        # Sparse clusters of lime-washed courtyard homes interrupted by dark cypress spires.
        for col,count in [(577,7),(712,10),(867,12),(1085,5),(1317,12),(1430,9)]:
            for j in range(count):
                t=col+7*(j-count/2)+r(-1.2,1.2)
                row=r(5.1,9.8)
                x,y,z,_=point(t,row)
                if z<7:continue
                yaw=atan2(y,x)+r(-.18,.18)
                w,d,h=r(258,415),r(293,429),r(164,274)
                cream=g.tint((.43,.295,.161),r(.54,1.17))
                g.box(group,(x,y,z+(h-149)/2),(w,d,h+149),cream,yaw)
                g.box(group,(x,y,z+h),(w+26,d+17,18),g.tint(cream,1.34),yaw)
                door=g.plus((x,y,z+h*.33),g.rot((-w*.5-4,r(-d*.21,d*.21),0),yaw))
                g.box(group,door,(14,62,h*.77),(.011,.014,.014),yaw)
                if j%3==1:
                    x,y,z,_=point(t+2.3,row-.28)
                    if z>0:tree(x,y,z-12,r(152,288),True)
        return g.groups[group]
    finally:
        g.groups=old

def cliff(name,mat,node,link,prop,sample,vertex):
    """Break up stretched polar texels on long cut faces with a rock outcrop
    projection along elevation and arc length. Keep the original drainage map."""
    import unreal as u
    def code(label,expr,x,y,n,**pins):
        inputs=[]
        for key in pins:
            a=u.CustomInput()
            a.set_editor_property('input_name',key)
            inputs.append(a)
        obj=node('Custom',x,y,code=expr,inputs=inputs,description=label,
                 output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(n)))
        for key,value in pins.items():link(value,obj,key)
        return obj
    world=node('WorldPosition',-2060,-180)
    plane=code('Hillside projection',"""
        float az=atan2(P.y,P.x);
        float z=P.z+295.*sin(19.*az)+81.*sin(87.*az)+100.*sin(length(P.xy)*.00097);
        return float2(az*.318309886+.504+z*.0000025, .7-z/26500.);
    """,-1640,-180,2,P=world)
    albedo=sample('Color',-1240,-500)
    ledge=sample('Color',-1220,-150)
    link(plane,ledge,'UVs')
    prop(code('Mineral bands and cool distant slopes',"""
        float farRange=smoothstep(49000.,138000.,length(P.xy));
        float3 base=lerp(Soil.rgb,Rock.rgb,.48+.14*farRange);
        base*=lerp(float3(.96,1.,1.05),float3(.71,.88,1.04),farRange);
        return base;
    """,-620,-380,3,Soil=albedo,Rock=ledge,P=world),'BASE_COLOR')
    prop(code('Broad relief',"""
        return normalize(float3(Slope.xy*.28,1.));
    """,-595,272,3,Slope=sample('Normal',-1220,219)),'NORMAL')
    prop(sample('Rough',-740,485),'ROUGHNESS','R')
    prop(node('Constant',-300,20,r=.13),'SPECULAR')

def apply():
    import unreal as u
    import galilee_materials as m
    import galilee_build as b
    old=['EastBank_'+x for x in ('Foothills','Scarps','Highlands','LakesideGroves')]
    names=['LowerGalilee_'+x for x in LABELS]
    scene=b.actors.get_all_level_actors()
    existing={a.get_actor_label():a for a in scene if a.get_actor_label() in names}
    retiring=[a for a in scene if a.get_actor_label() in old]
    assert len(retiring)==4 or len(existing)==4
    prev=m.folder,m.src
    m.folder,m.src=DST,ROOT
    try:
        for key,name in zip(LABELS,names):
            ground=key!='Orchards'
            m.surface(key,key if ground else None,cliff if key in ('Bashan','Gorges') else None)
            mat=u.load_asset(DST+'/Surfaces/M_'+key)
            assert mat,key
            path=DST+'/Meshes/SM_'+key
            if b.lib.does_asset_exist(path):
                mesh=u.load_asset(path)
            else:
                data=terrain(read(key)) if ground else details(read('Terraces'))
                mesh=b.mesh(key,data,path)
                u.log('GALILEE '+name+' triangles='+str(len(data[3])))
                del data
                mesh.set_material(0,mat)
                assert b.lib.save_loaded_asset(mesh,False)
            actor=existing.get(name) or b.spawn(u.StaticMeshActor,name)
            c=actor.static_mesh_component
            c.set_static_mesh(mesh)
            c.set_material(0,mat)
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            # Keep contact shadows on the groves while limiting draw distance costs.
            c.set_editor_property('affect_distance_field_lighting',False)
        if retiring:assert b.actors.destroy_actors(retiring)
        u.log('GALILEE OK four shoreline meshes installed')
    finally:
        m.folder,m.src=prev

if __name__=='__main__':
    import numpy as np
    for k in LABELS:
        xyz,uv,col,faces=terrain(read(k)) if k!='Orchards' else details(read('Terraces'))
        assert len(xyz)==len(uv)==len(col)
        assert np.isfinite(xyz).all() and np.min(col)>=0 and np.max(col)<=1
        points=np.asarray(xyz)[faces]
        normal=np.cross(points[:,1]-points[:,0],points[:,2]-points[:,0])
        assert (np.linalg.norm(normal,axis=1)>1.e-3).all()
        if k!='Orchards':assert (normal[:,2]<0).all()
        print(k,len(xyz),'vertices',len(faces),'triangles')
