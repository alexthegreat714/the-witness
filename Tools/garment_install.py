"""Update the seven existing resident garments in place, preserving level references."""
from pathlib import Path
import sys,pickle
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_build as b, people_finish as look
for i in range(7):
    path=look.folder+'/Meshes/SM_Person%d_Retouched_Cloth'%i
    sm=u.load_asset(path)
    assert sm and sm.get_material(0)
    mat=sm.get_material(0)
    with (look.source/f'robe{i}.bin').open('rb') as stream:
        (pts,uv,colors,faces),anim=pickle.load(stream)
    buffers=u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices=[u.Vector(*p) for p in pts]
    buffers.uv0=[u.Vector2D(*v) for v in uv]
    buffers.uv1=buffers.uv0
    import street_binding as street
    if i in street.STYLES:
        buffers.uv1=[u.Vector2D(*v) for v in street.tags(i,'Cloth',uv)]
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
    u.log(f'CHECK Person {i} garment {len(pts)} vertices - {result}')
