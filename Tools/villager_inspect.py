"""List what an assembled villager is made of and what it depends on. Reads only."""
import unreal as u
cls = u.EditorAssetLibrary.load_blueprint_class('/Game/MetaHumans/Salter/BP_Salter')
sub = u.get_engine_subsystem(u.SubobjectDataSubsystem)
bp = u.load_asset('/Game/MetaHumans/Salter/BP_Salter')
u.log(f'CHECK parent {u.BlueprintEditorLibrary.get_blueprint_parent_class(bp) if hasattr(u.BlueprintEditorLibrary, "get_blueprint_parent_class") else ""}')
for h in sub.k2_gather_subobject_data_for_blueprint(bp):
    o = u.SubobjectDataBlueprintFunctionLibrary.get_object(sub.k2_find_subobject_data_from_handle(h))
    if not o:
        continue
    line = f'{o.get_name()} [{o.get_class().get_name()}]'
    if isinstance(o, u.SkeletalMeshComponent):
        m = o.get_editor_property('skeletal_mesh_asset')
        line += f' mesh={m.get_name() if m else None} mode={o.get_editor_property("animation_mode")} anim={o.get_editor_property("anim_class")}'
        if m:
            line += f' lods={u.EditorSkeletalMeshLibrary.get_lod_count(m) if hasattr(u, "EditorSkeletalMeshLibrary") else u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem).get_lod_count(m)} post={m.get_editor_property("post_process_anim_blueprint")}'
    u.log('CHECK part '+line)
reg = u.AssetRegistryHelpers.get_asset_registry()
reg.scan_paths_synchronous(['/Game/MetaHumans'], True)
opt = u.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True)
seen, queue = set(), ['/Game/MetaHumans/Salter/BP_Salter']
while queue:
    p = queue.pop()
    if p in seen:
        continue
    seen.add(p)
    if p.startswith('/Game'):
        queue += [str(d) for d in reg.get_dependencies(p, opt) or []]
u.log('CHECK scripts '+', '.join(sorted(p for p in seen if p.startswith('/Script'))))
u.log('CHECK plugins '+', '.join(sorted(p for p in seen if not p.startswith(('/Script', '/Game', '/Engine')))))
u.log(f'CHECK game packages {sum(p.startswith("/Game") for p in seen)}')
ANIM = '/MetaHumanCharacter/Optional/Animation/UEFNAnimPreset/Locomotion/'
for c in ('AS_MH_Neutral_Stand_Idle_Loop', 'AS_MH_Neutral_Walk_Loop_F'):
    a = u.load_asset(ANIM+c)
    o = u.AnimPoseEvaluationOptions()
    o.extract_root_motion = True
    q = [u.AnimPoseExtensions.get_bone_pose(u.AnimPoseExtensions.get_anim_pose_at_time(a, t, o), 'root', u.AnimPoseSpaces.WORLD).translation for t in (0, a.get_play_length()*.999)]
    r = a.get_editor_property('enable_root_motion'), a.get_editor_property('force_root_lock')
    u.log(f'CHECK clip {c} skeleton {a.get_editor_property("target_skeleton").get_path_name() if False else ""} root {q[0]} -> {q[1]} length {a.get_play_length()} rootmotion {r}')
for p in ('/Game/MetaHumans/Salter/Body/SKM_Salter_BodyMesh',):
    m = u.load_asset(p)
    u.log(f'CHECK skeleton {m.skeleton.get_path_name()} compatible {[str(x) for x in m.skeleton.get_editor_property("compatible_skeletons")] if hasattr(m.skeleton, "compatible_skeletons") else "?"}')
