"""Blender in background, CPU modelling only. No scene rendering.
blender -b -t 2 --factory-startup --python-exit-code 1 --python Tools/village_pottery.py
"""
from pathlib import Path
import bpy,bmesh,json
from math import cos,sin,tau,pi
output=Path(__file__).resolve().parents[1]/'ArtSource'/'Households'
output.mkdir(parents=True,exist_ok=True)
models={}
def turn(name,profile,n,wear):
    mesh=bmesh.new()
    rings=[]
    for j,(r,z) in enumerate(profile):
        row=[]
        for i in range(n):
            a=i*tau/n
            rr=r*(1+.014*sin(3*a+z*.079)+.01*cos(5*a-.11*z))
            row.append(mesh.verts.new((rr*cos(a),rr*sin(a),z+wear*r*.024*sin(3*a+z*.13))))
        rings.append(row)
    for bot,top in zip(rings,rings[1:]):
        for i in range(n):
            mesh.faces.new((bot[i-1],bot[i],top[i],top[i-1]))
    mesh.faces.new(tuple(reversed(rings[0])))
    mesh.faces.new(rings[-1])
    mesh.normal_update()
    edges=[e for e in mesh.edges if e.calc_face_angle()>.66 and e.calc_length()>.27]
    bmesh.ops.bevel(mesh,geom=edges,offset=.105,segments=2,affect='EDGES',clamp_overlap=True)
    bmesh.ops.triangulate(mesh,faces=list(mesh.faces))
    mesh.verts.index_update()
    pts=[list(v.co) for v in mesh.verts]
    faces=[[v.index for v in reversed(list(f.verts))] for f in mesh.faces]
    assert all(e.is_manifold for e in mesh.edges) and mesh.calc_volume(signed=True)>0
    models[name]=[pts,faces]
    mesh.free()
    print(name,len(pts),len(faces))
# Clay slip, wheel-thrown foot, projecting lip, concave interior.
turn('bowl',[(5.1,0),(5.2,.7),(4.9,1.2),(7,2),(10.5,4.1),(12.9,6.8),(13.6,8.6),
             (14.1,8.9),(14,9.6),(13.2,9.8),(12.8,9.1),(11.8,6.9),(9.9,5.1),(6,3.2),(3,2.7)],32,.76)
turn('jug',[(4,0),(4.2,.7),(3.7,1.2),(4.6,2.1),(7.4,6),(8.5,10),(8.4,12),(7.5,15),
            (4.1,17.6),(3.3,18.1),(3.4,19.1),(2.6,19.5),(2.6,22),(3.4,23),
            (3.5,24.2),(2.1,24.3),(1.6,23),(1.65,18.6),(2.8,17),(5.9,14.6),(6.8,10),(4,5)],28,.6)
turn('lamp',[(3.2,0),(4.7,1),(5.4,2.5),(5.1,3.2),(3.2,3.9),(2.3,4.6),(1.55,4.5),
             (1.55,3.8),(3.4,2.9),(3.7,2),(2,1.25)],24,.36)
(output/'lathe.json').write_text(json.dumps(models,separators=(',',':')))
