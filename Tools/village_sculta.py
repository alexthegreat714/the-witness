"""Build local market props with the Sculta 0.4.7 CPU CLI, outside cooked content.
Usage: python Tools/village_sculta.py PATH_TO_SCULTA
"""
from pathlib import Path
import sys,subprocess,json
from collections import Counter
from math import dist
root=Path(__file__).resolve().parents[1]
out=root/'ArtSource/Households'
tmp=root/'Unreal/Saved/HouseholdBuild'
recipes={
'weight':'''weight = revolve([(0,0),(2.6,0),(3.35,.42),(3.58,.93),(3.64,1.81),(3.56,2.06),(3.28,2.2),(3.5,2.37),(3.38,2.77),(3.1,3.38),(2.9,3.58),(2.4,3.76),(2.06,3.8),(1.98,3.56),(1.78,3.56),(1.71,3.8),(0,3.8)],segs=26)
  | cut(cyl(.35,.8,16),at=[(-.76,0,3.7),(.76,0,3.7)])''',
'measure':'''barley = revolve([(0,0),(4.5,0),(4.9,.24),(5,.9),(4.7,1.26),(5.4,2.2),(6,3.8),(6.48,6.5),(6.56,8.1),(6.6,8.65),(6.33,8.84),(6.48,9.15),(6.33,9.52),(6.6,9.72),(6.7,10.44),(6.58,10.57),(6.68,10.8),(7.15,11.32),(7.21,12.15),(6.9,12.44),(6.34,12.57),(5.94,12.13),(5.74,6.8),(5.28,4.43),(4.58,2.4),(3.85,1.65),(0,1.65)],segs=30)''',
'lamp':'''lamp = revolve([(0,0),(3.8,0),(4.2,.75),(4.5,.89),(5.31,1.53),(6.74,2.08),(8.5,3.7),(9,5.1),(8.87,5.3),(8.95,5.8),(9.37,6.08),(9.32,6.59),(8.7,6.81),(8.06,6.75),(7.74,6.34),(7.13,5.97),(5,5.4),(3.2,6.15),(2.85,6.58),(2.34,6.45),(2.19,5.59),(3.8,4.43),(6.5,4),(4.32,2.42),(0,1.2)],segs=30)
  | cut(cyl(.49,4,12),at=[(6.3,0,5.8),(-3.15,5.45596,5.8),(-3.15,-5.45596,5.8)])'''
}
def main():
    cli=Path(sys.argv[1]).resolve()
    tmp.mkdir(parents=True,exist_ok=True)
    out.mkdir(parents=True,exist_ok=True)
    models={}
    for key,recipe in recipes.items():
        path=tmp/(key+'.stl')
        run=subprocess.run([str(cli),'eval','--strict','--no-fs','--out',str(path),'-'],input=recipe,text=True,capture_output=True,check=False)
        print(run.stdout,run.stderr)
        assert run.returncode==0 and 'WT=ok' in run.stdout+run.stderr
        import trimesh
        obj=trimesh.load_mesh(path)
        assert obj.is_volume and obj.area_faces.min()>1e-14
        pts,faces=obj.vertices.tolist(),obj.faces[:,::-1].tolist()
        edges=Counter(tuple(sorted((a,b))) for tri in faces for a,b in zip(tri,tri[1:]+tri[:1]))
        assert len(pts)-len(edges)+len(faces)>=-6 and all(n==2 for n in edges.values())
        models[key]=(pts,faces)
    (out/'market.json').write_text(json.dumps(models,separators=(',',':')))
if __name__=='__main__':main()
