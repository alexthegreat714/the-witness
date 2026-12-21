"""Update the seven resident hair and lower-body sections in place, preserving level references."""
from pathlib import Path
import sys,pickle
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_build as b
def replace_section(i,section,data,carrier=False,retouched=False):
    path='/Game/FirstCatch/Meshes/SM_'+('Parcel' if carrier else f'Person{i}')+'_'+section
    if retouched:
        assert not carrier and section=='Retouched_Cloth'
        path=f'/Game/FirstCatch/Finish/People/Meshes/SM_Person{i}_Retouched_Cloth'
    if carrier and not b.lib.does_asset_exist(path):
        source=('/Game/FirstCatch/Finish/People' if section.endswith('Cloth') else '/Game/FirstCatch')
        assert b.lib.duplicate_asset(source+f'/Meshes/SM_Person{i}_{section}',path)
    sm=u.load_asset(path)
    assert sm and sm.get_material(0)
    mat=sm.get_material(0)
    (pts,uv,colors,faces),anim=data
    assert len(anim)==6 and all(len(channel)==len(pts) for channel in anim)
    buffers=u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices=[u.Vector(*p) for p in pts]
    buffers.uv0=[u.Vector2D(*v) for v in uv]
    buffers.uv1=buffers.uv0
    if not carrier and section.startswith('Hands_'):
        import street_binding as street
        if i in street.STYLES:
            buffers.uv1=[u.Vector2D(*v) for v in street.tags(i,section,uv)]
    for j,channel in enumerate(anim):
        setattr(buffers,'uv'+str(j+2),[u.Vector2D(*v) for v in channel])
    buffers.vertex_colors=[u.LinearColor(*c,1) for c in colors]
    buffers.triangles=[u.IntVector(*t) for t in faces]
    dyn=u.DynamicMesh()
    dyn.append_buffers_to_mesh(buffers)
    opts=u.GeometryScriptCopyMeshToAssetOptions()
    opts.enable_recompute_normals=True
    opts.enable_recompute_tangents=True
    result=u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dyn,sm,opts,u.GeometryScriptMeshWriteLOD())
    assert 'SUCCESS' in str(result).upper(),result
    sm.set_material(0,mat)
    assert b.lib.save_loaded_asset(sm,False)
    u.log(f'CHECK Person {i} {section} {len(pts)} vertices - {result}')

def install(hands=False,indices=range(7)):
    for i in indices:
        with (Path(__file__).parent/'baked'/f'resident{i}.bin').open('rb') as stream:
            bank=pickle.load(stream)
        if hands:
            key,=[k for k in bank if k.startswith('Hands_')]
            replace_section(i,key,bank[key])
        else:
            replace_section(i,'Residents_Skin',bank['Residents_Skin'])

if __name__=='__main__':
    install()
