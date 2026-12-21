"""Bake and audit rigid Kinneret meshes using the Static Mesh Editor subsystem.
python -B Tools/run_shore.py render_inventory.py
python -B Tools/run_shore.py market_geometry.py
python -B Tools/run_shore.py render_inventory.py
python -B Tools/run_shore.py nanite_materials.py
Re-run both after regenerating the market. A second run checks persisted data.
"""
import json, shutil
from pathlib import Path

# VSM jobs scale with the bounds of a component in each light view. A single
# batch of windows can span 163 m even though it contains just 1,476 triangles.
# These are rigid composites only. The rower, sail cloth, moving nets, skiff,
# WPO plants and actors that change appearance during missions are separate.
def broad_caster(path):
    folder, name = path.rsplit('/', 1)
    if folder == '/Game/Galilee/Meshes':
        return name in {
            'SM_Walls_Ashlar', 'SM_Window_Wood', 'SM_Roof_Mud', 'SM_Plaster_Lime',
            'SM_Ribs_Wood', 'SM_Mast_Wood', 'SM_Rigging_Rope', 'SM_Seats_Wood',
            'SM_Bank_Rock',
        }
    if folder == '/Game/FirstCatch/Households/Meshes':
        return name.rsplit('_', 1)[0] in {
            'SM_Household_Copper', 'SM_Household_Harvest', 'SM_Household_Reed',
            'SM_Household_Slip', 'SM_Household_Stone', 'SM_Household_Wood',
        }
    return path in {
        '/Game/Galilee/LakesideMeshes/SM_Lake_Hull_Wood',
        '/Game/FirstCatch/Finish/Ridge/Meshes/SM_Orchards',
        '/Game/FirstCatch/Water/Meshes/SM_Bed_Shore',
    }

def classify(path):
    if broad_caster(path):return 'caster'
    name=path.rsplit('/',1)[1]
    if path.startswith('/Game/FirstCatch/MarketRoad/Meshes/') and name.startswith(('SM_StoneCourse_', 'SM_BrokenEaves_', 'SM_LaneGround_', 'SM_Wayside_')):
        return 'ground' if name.startswith('SM_LaneGround_') else 'rigid'
    if path.startswith('/Game/FirstCatch/Finish/Ridge/') and name in ('SM_Bashan','SM_Gorges','SM_Terraces'):
        return 'ridge'
    if path.startswith('/Game/FirstCatch/West/Meshes/'):
        if name.startswith(('SM_Valley_Ridges_','SM_Valley_Talus_')):return 'ridge'
        if name.startswith('SM_Valley_Fields_'):return 'ground'
    if path.startswith('/Game/FirstCatch/Banks/Meshes/'):
        if name in ('SM_Jordan_Outcrops','SM_Jordan_Terraces'):return 'ground'
        if name in ('SM_Jordan_PilgrimRoad','SM_Jordan_Gravel'):return 'rigid'
    if name in ('SM_Lake_Quay_Ashlar','SM_Lake_Jetty_Rock','SM_Bed_Rock','SM_Talus','SM_Coping_Sunstone',
                'SM_Pebbles_Rock','SM_Pebbles_Shore','SM_Poles_Wood','SM_Pot_Mud','SM_Gunwale_Wood',
                'SM_Strand_Shore','SM_Doors_Wood','SM_Clay','SM_Litter'):
        return 'rigid'
    if (path.startswith('/Game/FirstCatch/TreeGen/') and name.endswith(('BarkEaves','Bark')) and 'Grove' not in name) or name in (
            'SM_Weave_Reed','SM_Fruit','SM_Cane','SM_Trade','SM_Silver','SM_Flax','SM_Twine','SM_Skiff_Wood','SM_Skiff_Reed'):
        return 'lod'
    return ''

def install():
    import unreal as u
    # The editor subsystem collection is not initialized in a Python commandlet.
    # Its stateless mesh operations also work on the class default object.
    editor=u.get_default_object(u.StaticMeshEditorSubsystem)
    root=Path(__file__).resolve().parents[1]/'Unreal'
    work=root/'Saved/Reconstruction'
    backup=work/'Originals'
    report=[]
    rows=json.loads((work/'inventory.json').read_text())
    # Retain a control only when the entire caster set is still conventional.
    # A repeat build must not replace the baseline with a converted inventory.
    before=work/'preCasterInventory.json'
    casters=[row for row in rows if broad_caster(row['path'])]
    if casters and not before.exists() and all(row['NaniteEnabled']=='False' for row in casters):
        shutil.copy2(work/'inventory.json',before)
    for row in rows:
        package=row['path']
        kind=classify(package)
        if not kind or (kind!='caster' and int(row['Triangles'])<2000 and row['NaniteEnabled']!='True'):continue
        mesh=u.load_asset(package)
        assert mesh and mesh.get_class().get_name()=='StaticMesh',package
        rel=Path(package[6:]+'.uasset')
        assert rel.suffix=='.uasset' and '..' not in rel.parts and not rel.is_absolute()
        count=editor.get_lod_count(mesh)
        nanite=editor.get_nanite_settings(mesh)
        change=False
        if kind=='lod':
            if count==1 and not nanite.enabled:
                settings=u.StaticMeshReductionOptions()
                settings.auto_compute_lod_screen_size=False
                settings.reduction_settings=[u.StaticMeshReductionSettings(percent_triangles=p,screen_size=s)
                                             for p,s in ((1.,1.),(.56,.22),(.26,.072))]
                editor.set_lods(mesh,settings)
                assert editor.get_lod_count(mesh)==3, package
                change=True
            verts=[editor.get_number_verts(mesh,i) for i in range(editor.get_lod_count(mesh))]
            assert len(verts)>=2 and 0<verts[-1]<verts[0],(package,verts)
        else:
            # Skip incomplete or non-opaque material bindings. No WPO foliage, skiffs,
            # handwork, outfit segments, or shoreline water surfaces are on this list.
            mats=[s.material_interface for s in mesh.static_materials]
            if not mats or any(not m or m.get_base_material().get_editor_property('blend_mode')!=u.BlendMode.BLEND_OPAQUE for m in mats):
                u.log_warning('CHECK skipping non-opaque mesh '+package)
                continue
            # "Auto" replaces FallbackRelativeError during the mesh build. Explicitly
            # select a percentage for collision surfaces to avoid flattening the road.
            full_fallback=kind in ('ground','caster')
            enum=type(nanite.fallback_target)
            target=next(getattr(enum,k) for k in dir(enum)
                        if ('PERCENT' if full_fallback else 'RELATIVE') in k)
            if (not nanite.enabled or nanite.fallback_target!=target or
                    (full_fallback and nanite.fallback_percent_triangles!=1.)):
                nanite.enabled=True
                nanite.fallback_target=target
                nanite.explicit_tangents=kind!='ridge'
                # Collision uses the fallback. Retain the entire rutted walkable surface.
                nanite.fallback_relative_error=0. if full_fallback else {'ridge':1.,'rigid':.32}[kind]
                nanite.fallback_percent_triangles=1.
                editor.set_nanite_settings(mesh,nanite,True)
                check=editor.get_nanite_settings(mesh)
                assert check.enabled and check.fallback_target==target
                change=True
            verts=[]
        if change:
            old=backup/rel
            old.parent.mkdir(exist_ok=True,parents=True)
            if not old.exists():shutil.copy2(root/'Content'/rel,old)
            assert u.EditorAssetLibrary.save_loaded_asset(mesh,False),package
        u.log('CHECK '+kind+' '+package+' '+str(verts)+' saved='+str(change))
        report.append(dict(asset=package,kind=kind,vertices=verts,changed=change))
    (work/'geometry.json').write_text(json.dumps(report,indent=1))
    u.log('CHECK geometry complete %d assets, %d changes'%(len(report),sum(r['changed'] for r in report)))

if __name__=='__main__':install()
