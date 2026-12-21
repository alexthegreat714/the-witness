"""Install dedicated market HISM prototypes. No level edits.
python -B Tools/run_shore.py market_thickets_install.py
"""
from pathlib import Path
from hashlib import sha256
import json
import struct
import sys

TOOLS=Path(__file__).resolve().parent
sys.path.insert(0,str(TOOLS))
SOURCE=TOOLS.parent/'ArtSource/MarketFlora/Thickets'
DEST='/Game/FirstCatch/MarketFlora/Thickets'
SIZES=(1.,.074,.026)
PIGMENT="""
    float warmth=.5+.28*sin(.009*Position.x+.018*Position.y)+.16*cos(.037*Position.y-.011*Position.x);
    float3 daylight=lerp(float3(.72,.82,.79),float3(.97,.82,.65),warmth);
    return Tint.rgb*daylight*(.85+.29*Seed);
"""
BREEZE="""
    float wave=.0071*Position.x+.0045*Position.y-TimeSec*1.23;
    float gust=.51+.32*sin(wave)+.17*sin(1.62*wave+.8);
    float along=sin(1.9*TimeSec+6.28*Seed+wave*.47);
    return Bend.y*float3(.27*along+.13*gust,1.23*gust+.45*along,-.13*gust);
"""


def material():
    import unreal as u
    e=u.MaterialEditingLibrary
    path=DEST+'/M_Thickets'
    if u.EditorAssetLibrary.does_asset_exist(path):
        mat=u.load_asset(path)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Thickets',DEST,u.Material,u.MaterialFactoryNew())
        mat.set_editor_property('two_sided',True)
        mat.set_editor_property('dithered_lod_transition',True)
        mat.set_editor_property('used_with_instanced_static_meshes',True)
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        def node(what,x,y,**kw):
            expr=e.create_material_expression(mat,getattr(u,'MaterialExpression'+what),x,y)
            for k,v in kw.items():expr.set_editor_property(k,v)
            return expr
        def prop(obj,key):
            assert e.connect_material_property(obj,'',getattr(u.MaterialProperty,'MP_'+key))
        def mathnode(title,y,expr,**pins):
            inputs=[]
            for k in pins:
                inp=u.CustomInput()
                inp.set_editor_property('input_name',k)
                inputs.append(inp)
            obj=node('Custom',-404,y,code=expr,inputs=inputs,description=title,
                     output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
            for k,v in pins.items():assert e.connect_material_expressions(v,'',obj,k)
            return obj
        seed=node('PerInstanceRandom',-1070,80)
        pos=node('WorldPosition',-1160,-176)
        v=node('VertexColor',-1065,-400)
        prop(mathnode('Pigment along the bank',-390,PIGMENT,Tint=v,Position=pos,Seed=seed),'BASE_COLOR')
        prop(mathnode('Transmission',-152,'return Tint.rgb*float3(.38,.55,.32);',Tint=v),'SUBSURFACE_COLOR')
        prop(mathnode('Wind follows the lake',135,BREEZE,Seed=seed,Position=pos,
                      TimeSec=node('Time',-1068,287),Bend=node('TextureCoordinate',-1021,546)),'WORLD_POSITION_OFFSET')
        prop(node('Constant',-425,440,r=.76),'ROUGHNESS')
        prop(node('Constant',-425,557,r=.19),'SPECULAR')
        assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
    assert all(mat.get_editor_property(p) for p in ('two_sided','dithered_lod_transition','used_with_instanced_static_meshes'))
    assert mat.get_editor_property('shading_model')==u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE
    return mat


def dynamic(blob):
    import unreal as u
    from market_flora_install import buffers
    vertices,uvs,colors,faces=buffers(blob)
    verts=u.GeometryScriptSimpleMeshBuffers()
    verts.vertices=[u.Vector(*p) for p in vertices]
    verts.uv0=[u.Vector2D(*p) for p in uvs]
    verts.vertex_colors=[u.LinearColor(*c,1) for c in colors]
    verts.triangles=[u.IntVector(*t) for t in faces]
    dyn=u.DynamicMesh()
    dyn.append_buffers_to_mesh(verts)
    return dyn


def install():
    import unreal as u
    # The subsystem collection is uninitialized in Python commandlets.
    editor=u.get_default_object(u.StaticMeshEditorSubsystem)
    mat=material()
    changes=0
    for species,spec in json.loads((SOURCE/'species.json').read_text()).items():
        path=DEST+'/'+spec['mesh']
        data=(SOURCE/(species+'.bin')).read_bytes()
        assert sha256(data).hexdigest()==spec['sha256']
        if not u.EditorAssetLibrary.does_asset_exist(path):
            lods=[]
            for count in spec['triangles']:
                n,t=struct.unpack_from('<II',data,0)
                assert t==count
                end=8+n*32+t*12
                lods.append(dynamic(data[:end]))
                data=data[end:]
            assert not data
            opt=u.GeometryScriptCreateNewStaticMeshAssetOptions()
            opt.enable_recompute_normals=True
            opt.enable_recompute_tangents=True
            opt.enable_collision=False
            opt.enable_nanite=False
            result=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(lods,path,opt)
            sm=result[0] if isinstance(result,tuple) else result
            assert sm,path
        else:sm=u.load_asset(path)
        assert editor.get_lod_count(sm)==3,path
        changed=False
        # The default mesh group otherwise rebuilds subsequent levels at 50%
        # from LOD0, discarding the incoming crowns for those screen sizes.
        for index in (1,2):
            rs=editor.get_lod_reduction_settings(sm,index)
            if rs.get_editor_property('base_lod_model')!=index or rs.get_editor_property('percent_triangles')!=1.:
                rs.set_editor_property('base_lod_model',index)
                rs.set_editor_property('percent_triangles',1.)
                rs.set_editor_property('percent_vertices',1.)
                editor.set_lod_reduction_settings(sm,index,rs)
                changed=True
        if sm.get_material(0)!=mat:
            sm.set_material(0,mat)
            changed=True
        def sizes_ok():
            sizes=editor.get_lod_screen_sizes(sm)
            return len(sizes)==3 and all(abs(a-b)<1e-5 for a,b in zip(sizes,SIZES))
        if not sizes_ok():
            assert editor.set_lod_screen_sizes(sm,list(SIZES)),path
            changed=True
        assert sizes_ok() and sm.get_material(0)==mat
        counts=[sm.get_num_triangles(i) for i in range(3)]
        assert counts==spec['triangles'],(species,counts,spec['triangles'])
        if changed:
            assert u.EditorAssetLibrary.save_loaded_asset(sm,False),path
            changes+=1
        u.log('CHECK thickets '+species+' LOD triangles '+str(counts))
    u.log('CHECK market thickets installed, '+str(changes)+' changed')


if __name__=='__main__':install()
