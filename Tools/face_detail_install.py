"""Replace only active resident head, brow and iris sections in Kinneret."""
from pathlib import Path
import sys,pickle
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b
table=pickle.loads((tools/'baked/face_detail.bin').read_bytes())
portraits=pickle.loads((tools/'baked/portraits.bin').read_bytes())
table.update({'SM_'+tag+'_Portrait':data for tag,data in portraits.items() if tag.endswith('_Iris')})
for label,((pts,uv,colors,faces),anim) in table.items():
    path='/Game/FirstCatch/'+('' if label.startswith('SM_Person') else 'Banks/Performance/')+'Meshes/'+label
    sm=u.load_asset(path)
    assert sm and sm.get_material(0)
    mat=sm.get_material(0)
    buffers=u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices=[u.Vector(*p) for p in pts]
    buffers.uv0=[u.Vector2D(*v) for v in uv]
    if len(anim)==6:buffers.uv1=buffers.uv0
    for j,channel in enumerate(anim):
        setattr(buffers,'uv'+str(j+8-len(anim)),[u.Vector2D(*v) for v in channel])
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
    u.log(f'CHECK fitted {label} {len(pts)} vertices')
import resident_groom_install
resident_groom_install.install()
