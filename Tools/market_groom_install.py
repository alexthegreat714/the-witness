"""Refresh the active Kinneret market grooms without replacing level references.

Run 'python Tools/run_shore.py market_groom_install.py' after baking groom.py.
"""
from pathlib import Path
import pickle
import re
import sys

tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import groom

def active_meshes():
    # Keep the ten pre-existing asset names even on subsequent passes. Some
    # unused historical alternatives on disk share the same actor prefix.
    path=tools.parent/'Unreal/Content/FirstCatch/Kinneret.umap'
    names=set(re.findall(rb'SM_Groom_(MarketNPC[0-4]_Head_(?:Brow|Skin))_([0-9a-f]{12})',path.read_bytes()))
    assert len(names)==10, names
    mapping={k.decode():groom.root+'/Meshes/SM_Groom_'+k.decode()+'_'+suffix.decode() for k,suffix in names}
    assert len(mapping)==10
    return mapping

def install():
    import unreal as u
    import galilee_build as b, galilee_materials as m
    table=pickle.loads(groom.bank.read_bytes())
    paths=active_meshes()
    assert set(paths)==set(table)
    meshes={k:u.load_asset(p) for k,p in paths.items()}
    assert all(meshes.values())
    old=m.folder
    try:
        m.folder=groom.root
        m.surface('Fibre',None,groom.shader)
    finally:
        m.folder=old
    mat=u.load_asset(groom.root+'/Surfaces/M_Fibre')
    assert mat
    total=0
    for label,mesh in sorted(meshes.items()):
        (pts,uv,colors,faces),anim=table[label]
        assert len(anim)==5 and len(pts)==len(uv)==len(colors)
        buffers=u.GeometryScriptSimpleMeshBuffers()
        buffers.vertices=[u.Vector(*p) for p in pts]
        buffers.uv0=[u.Vector2D(*v) for v in uv]
        buffers.uv1=buffers.uv0
        for j,channel in enumerate(anim):
            setattr(buffers,'uv'+str(j+2),[u.Vector2D(*v) for v in channel])
        buffers.vertex_colors=[u.LinearColor(*c,1) for c in colors]
        buffers.triangles=[u.IntVector(*t) for t in faces]
        dyn=u.DynamicMesh()
        dyn.append_buffers_to_mesh(buffers)
        opts=u.GeometryScriptCopyMeshToAssetOptions()
        opts.enable_recompute_normals=True
        opts.enable_recompute_tangents=True
        result=u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dyn,mesh,opts,u.GeometryScriptMeshWriteLOD())
        assert 'SUCCESS' in str(result).upper(),result
        mesh.set_material(0,mat)
        assert b.lib.save_loaded_asset(mesh,False)
        total+=len(faces)
        u.log(f'CHECK market groom {label} {len(pts)} vertices {len(faces)} triangles')
    u.log(f'CHECK hair {len(meshes)} sections {total} triangles')

if __name__=='__main__':
    install()
