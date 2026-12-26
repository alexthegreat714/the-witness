"""List the hair parts of an assembled villager. Reads only."""
import unreal as u
sub = u.get_engine_subsystem(u.SubobjectDataSubsystem)
bp = u.load_asset('/Game/MetaHumans/Salter/BP_Salter')
for h in sub.k2_gather_subobject_data_for_blueprint(bp):
    o = u.SubobjectDataBlueprintFunctionLibrary.get_object(sub.k2_find_subobject_data_from_handle(h))
    if o and 'Groom' in o.get_class().get_name():
        g = o.get_editor_property('groom_asset')
        u.log(f'CHECK groom {o.get_name()} asset={g.get_path_name() if g else None} overrides={[m.get_path_name() if m else None for m in o.get_editor_property("override_materials")]} socket={o.get_editor_property("attachment_name")}')
        if g:
            for p in ('hair_groups_materials', 'hair_groups_cards', 'hair_groups_lod'):
                try:
                    for i, x in enumerate(g.get_editor_property(p)):
                        u.log(f'CHECK   {p}[{i}] '+x.export_text()[:900])
                except Exception as e:
                    u.log(f'CHECK   {p} {e}')
for p in u.EditorAssetLibrary.list_assets('/Game/MetaHumans/Salter/Grooms', True):
    a = u.load_asset(p)
    if isinstance(a, u.StaticMesh):
        b = a.get_bounding_box()
        u.log(f'CHECK mesh {a.get_name()} tris={a.get_num_triangles(0)} box={b.min.to_tuple()} {b.max.to_tuple()} uv={u.get_editor_subsystem(u.StaticMeshEditorSubsystem).get_num_uv_channels(a, 0)} mats={[m.material_interface.get_path_name() if m.material_interface else None for m in a.static_materials]}')
    elif isinstance(a, u.Texture2D):
        u.log(f'CHECK texture {a.get_name()} {a.blueprint_get_size_x()}x{a.blueprint_get_size_y()} srgb={a.srgb} {a.compression_settings}')
