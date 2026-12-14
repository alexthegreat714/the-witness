"""Build native UE assets from the TreeGen Studio Node bridge. No runtime plugin."""
import gc,json,struct,shutil,sys
from pathlib import Path
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b,galilee_materials as m
import treegen_sites as trees,treegen_understory as verge
ROOT=tools.parent/'ArtSource/TreeGen/Export'
DST='/Game/FirstCatch/TreeGen'
MODELS=json.loads((ROOT/'models.json').read_text())
def plan():
    for i,(species,x,y,z,h,yaw) in enumerate(trees.sites()):
        if species=='olive':
            name=('Courtyard','Netshade')[i%2]+('Grove' if i>1 else '')
            if i in (0,1,2):name+='Eaves'
        elif i==5:name='Quay'
        elif i in (6,8,10,16):name='Oasis'
        else:name='QuayGrove'
        yield name,x,y,z,h,yaw
    for i,(kind,x,y,z,h,yaw) in enumerate(verge.sites()):
        name={'shrub':'Oleander' if i in (2,5,11,14,16) else 'Rosemary','herb':'Thyme','reed':'Bulrush'}[kind]
        yield name,x,y,z,h,yaw

def shader(name,mat,node,link,prop,sample,vertex):
    leaf=name.endswith('Leaf')
    def fn(label,code,x,y,n=3,**pins):
        names=[]
        for key in pins:
            item=u.CustomInput()
            item.set_editor_property('input_name',key)
            names.append(item)
        out=node('Custom',x,y,description=label,code=code,inputs=names,
                 output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(n)))
        for k,v in pins.items():link(v,out,k)
        return out
    if leaf:
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        mat.set_editor_property('opacity_mask_clip_value',.37)
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    pos=node('WorldPosition',-2200,700)
    color=sample('Color',-1550,-690)
    detail=sample('Rough',-1470,60)
    norm=sample('Normal',-871,314)
    if leaf:
        prop(color,'OPACITY_MASK','A')
        tint=fn('Sunlit tips and cool lower shoots',"""
            float v=1.+.078*sin(.008*P.y+.019*P.x+.006*P.z)+.053*sin(.021*P.y-.009*P.x);
            return Albedo.rgb*AO.rgb*v*float3(1.07,1.02,.93);
        """,-635,-624,Albedo=color,AO=vertex,P=pos)
        prop(fn('Light in the blade','return Tint.rgb*float3(.48,.54,.32);',-288,-326,Tint=tint),'SUBSURFACE_COLOR')
    else:
        tint=fn('Trunk patina',"""
            float base=smoothstep(-8.,55.,P.z);
            return Albedo.rgb*AO.rgb*lerp(float3(.45,.50,.33),float3(1.04,.99,.88),base);
        """,-590,-615,Albedo=color,AO=vertex,P=pos)
    prop(tint,'BASE_COLOR')
    prop(norm,'NORMAL')
    prop(detail,'ROUGHNESS','G')
    prop(detail,'AMBIENT_OCCLUSION','R')
    prop(node('Constant',-451,231,r=.21 if leaf else .27),'SPECULAR')
    clock=node('Time',-1977,1256)
    wt=node('TextureCoordinate',-1542,851,coordinate_index=2)
    flex=node('TextureCoordinate',-1542,1164,coordinate_index=3)
    height=node('TextureCoordinate',-1542,1452,coordinate_index=4)
    # The same low-frequency displacement at the base of an attached leaf
    # and at the matching branch. Tip weight is authored by TreeGen.
    wind=fn('Lake breeze and TreeGen blade flutter',"""
        float wave=P.x*.008+P.y*.0048-T*1.13;
        float gust=.64+.50*sin(wave)+.16*cos(2.45*wave);
        float bend=saturate(H.x)*saturate(H.x)*clamp(.52*H.y,.58,4.0);
        float spring=sin(.71*T+P.y*.0035-P.x*.0024);
        float3 drift=bend*float3(.20*gust+.07*spring,1.08*gust+.23*spring,.09*spring);
        float angle=6.283185*W.y+T*(4.1+1.5*F.x);
        float flutter=W.x*(.08+.43*F.x+.25*F.y)*(.58+.48*gust);
        return drift+float3(.28*cos(angle),sin(angle),.48*sin(1.7*angle))*flutter;
    """,-768,915,P=pos,T=clock,W=wt,F=flex,H=height)
    prop(wind,'WORLD_POSITION_OFFSET')

def load(part,root=ROOT):
    buf=(root/(part['file']+'.bin')).read_bytes()
    n,f=struct.unpack_from('<2I',buf)
    assert (n,f)==(part['verts'],part['triangles']) and len(buf)==8+n*56+f*12
    offsets=8+n*56
    pos,uv,rgb,wt,flex,h=[],[],[],[],[],[]
    for v in struct.iter_unpack('<14f',buf[8:offsets]):
        pos.append(v[:3]);uv.append(v[3:5]);rgb.append(v[5:8])
        wt.append(v[8:10]);flex.append(v[10:12]);h.append(v[12:14])
    return (pos,uv,rgb,list(struct.iter_unpack('<3I',buf[offsets:]))),[wt,flex,h]

def library(root=ROOT,dst=DST,models=MODELS,keys=None,shader_fn=shader):
    previous=m.src,m.folder
    mats={};meshes={}
    try:
        m.src,m.folder=root,dst
        for key in (keys if keys is not None else dict.fromkeys(site[0] for site in plan())):
            model=models[key]
            for part in model['parts']:
                name=part['material']
                if name not in mats:
                    for k in ('Color','Normal','Rough'):
                        tex=m.texture(name+k)
                        if name.endswith('Leaf'):
                            tex.set_editor_property('address_x',u.TextureAddress.TA_CLAMP)
                            tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
                            if k=='Color':
                                try:
                                    tex.set_editor_property('alpha_coverage_thresholds',u.Vector4(0,0,0,.37))
                                    tex.set_editor_property('do_scale_mips_for_alpha_coverage',True)
                                except Exception as e:u.log_warning('TreeGen coverage '+str(e))
                            assert b.lib.save_loaded_asset(tex,False)
                    m.surface(name,name,shader_fn)
                    mats[name]=u.load_asset(dst+'/Surfaces/M_'+name)
                    assert mats[name]
                key=part['file']
                path=dst+'/Meshes/SM_'+key
                if b.lib.does_asset_exist(path):mesh=u.load_asset(path)
                else:
                    data,anim=load(part,root)
                    mesh=b.mesh(key,data,path,animation=anim)
                    del data,anim
                    gc.collect()
                mesh.set_material(0,mats[name])
                assert b.lib.save_loaded_asset(mesh,False)
                meshes[key]=mesh
                u.log('GALILEE TreeGen '+key+' '+str(part['triangles']))
    finally:m.src,m.folder=previous
    return meshes

def apply():
    actors={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert all(k in actors for k in (*trees.OLD,'Verge_WallHerbs','Verge_Colonies','Errand_Catch'))
    meshes=library()
    for label in trees.OLD:
        a=actors[label]
        a.modify();c=a.static_mesh_component;c.modify()
        a.set_actor_hidden_in_game(True);c.set_visibility(False)
        c.set_editor_property('cast_shadow',False)
        c.set_collision_profile_name('NoCollision')
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        a.set_actor_enable_collision(False)
    for i,(key,x,y,z,h,yaw) in enumerate(plan()):
        model=MODELS[key]
        scale=h/model['height']
        for part in model['parts']:
            label='TreeGen_%03d_'%i+('Leaf' if part['leaf'] else 'Bark')
            a=actors.get(label) or b.spawn(u.StaticMeshActor,label,x,y,z,yaw)
            a.modify()
            c=a.static_mesh_component;c.modify()
            a.set_actor_location_and_rotation(u.Vector(x,y,z),u.Rotator(roll=0,pitch=0,yaw=yaw),False,True)
            c.set_static_mesh(meshes[part['file']])
            a.set_actor_scale3d(u.Vector(scale,scale,scale))
            c.set_editor_property('bounds_scale',1.09)
            collide=not part['leaf'] and i<17
            if not collide:
                c.set_collision_profile_name('NoCollision')
                c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
                c.set_editor_property('affect_distance_field_lighting',False)
            else:
                c.set_collision_profile_name('BlockAll')
                c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
            a.set_actor_enable_collision(collide)
    verify()

def verify():
    actors={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    for key in trees.OLD:assert not actors[key].static_mesh_component.get_editor_property('visible')
    expected=0
    for i,(key,x,y,z,h,yaw) in enumerate(plan()):
        for part in MODELS[key]['parts']:
            expected+=1
            label='TreeGen_%03d_'%i+('Leaf' if part['leaf'] else 'Bark')
            a=actors[label]
            c=a.static_mesh_component
            assert c.get_material(0).get_name()=='M_'+part['material'],label
            assert c.get_editor_property('static_mesh').get_name()=='SM_'+part['file']
            assert c.get_editor_property('visible') and abs(a.get_actor_location().x-x)<.01
            assert abs(a.get_actor_scale3d().z*MODELS[key]['height']-h)<.05
            assert a.get_actor_enable_collision()==(i<17 and not part['leaf'])
    assert sum(k.startswith('TreeGen_') for k in actors)==expected
    u.log('GALILEE OK TreeGen '+str(i+1)+' plants, '+str(expected)+' components, level checked')

if __name__=='__main__':
    src=tools.parent/'Unreal/Content/FirstCatch/Kinneret.umap'
    backup=tools.parent/'Unreal/Saved/Kinneret-before-treegen.umap'
    if not backup.exists():shutil.copy2(src,backup)
    assert b.level.load_level('/Game/FirstCatch/Kinneret')
    apply()
    assert b.level.save_current_level()
    u.log('GALILEE OK saved TreeGen Kinneret')
