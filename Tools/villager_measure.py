"""Write one assembled villager's body, bones and two poses to disk for the tunic draper.

Run through run_shore.py. Reads assets only.
"""
import json
from pathlib import Path
import unreal as u

GAME = Path(__file__).resolve().parents[1]
OUT = GAME/'ArtSource/Villager'
NAME = next((a.split('=')[1] for a in u.SystemLibrary.get_command_line().split()
             if a.lower().startswith('-witnessrole=')), 'Salter')

registry = u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/Game/MetaHumans'], True)
meshes = [a.get_asset() for a in registry.get_assets_by_path('/Game/MetaHumans', True)
          if str(a.asset_class_path.asset_name) == 'SkeletalMesh']
for m in meshes:
    u.log(f'CHECK mesh {m.get_path_name()} bones {m.skeleton.get_name()} materials {[str(s.material_slot_name) for s in m.materials]}')
body = next(m for m in meshes if NAME in m.get_path_name() and 'body' in m.get_name().lower())


def matrix(t):
    r = t.rotation
    return dict(p=[t.translation.x, t.translation.y, t.translation.z], q=[r.x, r.y, r.z, r.w])


def read(asset):
    mesh = u.DynamicMesh()
    lod = u.GeometryScriptMeshReadLOD()
    lod.lod_type, lod.lod_index = u.GeometryScriptLODType.SOURCE_MODEL, 0
    u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(asset, mesh, u.GeometryScriptCopyMeshFromAssetOptions(), lod)
    points, _ = u.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, False)[-2:]
    points = u.GeometryScript_List.convert_vector_list_to_array(points)
    faces, _ = u.GeometryScript_MeshQueries.get_all_triangle_indices(mesh, False)[-2:]
    faces = u.GeometryScript_List.convert_triangle_list_to_array(faces)
    bones = u.GeometryScript_BoneWeights.get_all_bones_info(mesh)
    return mesh, points, faces, bones[-1] if isinstance(bones, tuple) else bones


def skin(mesh, i):
    found = u.GeometryScript_BoneWeights.get_vertex_bone_weights(mesh, i)
    rows = next(x for x in found if isinstance(x, (list, u.Array))) if isinstance(found, tuple) else found
    return [[w.bone_index, round(w.weight, 5)] for w in rows if w.weight > 0]


mesh, points, faces, bones = read(body)
points, faces = list(points), [(f.x, f.y, f.z) for f in faces]
weights = [skin(mesh, i) for i in range(len(points))]
# The neck and collar belong to the head's mesh. The cloth has to rest on them.
head = next(m for m in meshes if NAME in m.get_path_name() and 'face' in m.get_name().lower())
mesh, more, tris, theirs = read(head)
place = {str(b.name): i for i, b in enumerate(bones)}


def ours(i):
    while str(theirs[i].name) not in place:
        i = theirs[i].parent_index
    return place[str(theirs[i].name)]


# A veil rests on the whole head.
place_z = bones[place['head']].world_transform.translation.z-2.4
keep = {}
for f in tris:
    if NAME in ('Miriam', 'Widow') or max(more[k].z for k in (f.x, f.y, f.z)) < place_z:
        for k in (f.x, f.y, f.z):
            if k not in keep:
                keep[k] = len(points)
                points.append(more[k])
                weights.append([[ours(b), w] for b, w in skin(mesh, k)])
        faces.append(tuple(keep[k] for k in (f.x, f.y, f.z)))
u.log(f'CHECK neck adds {len(keep)} points')
# And on the hair, which stands well clear of it where it is pinned up.
hair = []
if NAME in ('Miriam', 'Widow'):
    for a in registry.get_assets_by_path(f'/Game/MetaHumans/{NAME}/Grooms', True):
        if str(a.asset_name).startswith('Hair_') and '_CardsMesh_' in str(a.asset_name) and str(a.asset_name).endswith('_LOD1'):
            shape, lod = u.DynamicMesh(), u.GeometryScriptMeshReadLOD()
            lod.lod_type, lod.lod_index = u.GeometryScriptLODType.SOURCE_MODEL, 0
            u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(a.get_asset(), shape, u.GeometryScriptCopyMeshFromAssetOptions(), lod)
            found, _ = u.GeometryScript_MeshQueries.get_all_vertex_positions(shape, False)[-2:]
            found = [[p.x, p.y, p.z] for p in u.GeometryScript_List.convert_vector_list_to_array(found)]
            u.log(f'CHECK hair {a.asset_name} {len(found)} points {[[round(f(p[k] for p in found), 1) for k in range(3)] for f in (min, max)] if found else None}')
            hair += found
data = dict(mesh=body.get_path_name(), points=[[p.x, p.y, p.z] for p in points],
            faces=[list(f) for f in faces], weights=weights,
            bones=[dict(name=str(b.name), parent=b.parent_index, world=matrix(b.world_transform)) for b in bones], poses={})
names = [b['name'] for b in data['bones']]
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from villager_pose import Clip
for key in ('Idle', 'Walk'):
    clip = Clip(key, body, bones)
    # The walk repeats once a second.
    frames = [dict(zip(names, map(matrix, clip.world(k/24.)))) for k in range(1 if key == 'Idle' else 24)]
    data['poses'][key.lower()] = dict(length=clip.length, frames=frames)
    u.log(f'CHECK pose {key} {clip.length:.2f}s {len(frames)} frames')
OUT.mkdir(parents=True, exist_ok=True)
(OUT/f'{NAME.lower()}_body.json').write_text(json.dumps(data))
if hair:
    (OUT/f'{NAME.lower()}_hair.json').write_text(json.dumps(hair))
low, high = [[f(p[k] for p in data['points']) for k in range(3)] for f in (min, max)]
u.log(f'CHECK measured {len(points)} points {len(faces)} triangles {len(bones)} bones, bounds {low} {high}')
