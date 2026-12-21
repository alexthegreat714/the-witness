"""Inspect actual Kinneret mesh dependencies with the editor's null RHI."""
import json
from pathlib import Path
import unreal as u

def inventory():
    registry=u.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(True)
    options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
    deps=registry.get_dependencies('/Game/FirstCatch/Kinneret',options)
    rows=[]
    for pkg in sorted(str(p) for p in deps if str(p).startswith('/Game/')):
        for asset in registry.get_assets_by_package_name(pkg):
            if str(asset.asset_class_path.asset_name)!='StaticMesh':continue
            keys=('Triangles','Vertices','LODs','NaniteEnabled','Materials','ApproxSize')
            row=dict(path=pkg)
            row.update({k:str(asset.get_tag_value(k) or '') for k in keys})
            rows.append(row)
    dest=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Reconstruction'
    dest.mkdir(parents=True,exist_ok=True)
    (dest/'inventory.json').write_text(json.dumps(rows,indent=1))
    u.log('CHECK inspected %d meshes %r'%(len(rows),rows[:2]))
    u.log('CHECK Nanite %d multi-LOD %d'%(sum(x['NaniteEnabled']=='True' for x in rows),sum(int(x['LODs'] or 0)>1 for x in rows)))
if __name__=='__main__':inventory()
