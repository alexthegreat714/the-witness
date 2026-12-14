"""Actual quest props: inventory changes persist across loads via actor tags."""
import galilee_model as g
from math import sin,cos,tau,pi
def build(folder):
    import unreal as u
    import galilee_build as b
    g.groups.clear()
    # Shallow woven platter at Hannah's work bench and a low stool for the twine.
    for x,y,z,w,d in [(54,139,83,113,53),(442,-193,65,64,52)]:
        for dx in (-1,1):
            for dy in (-1,1):
                g.tube('Counter',(x+dx*w*.46,y+dy*d*.42,-5),(x+dx*w*.41,y+dy*d*.4,z-1),4.4,3.8,(.42,.25,.095),10)
        for j in range(4):
            g.box('Counter',(x,y+d*(j-1.5)*.25,z),(w,d*.243,4.1),(.64,.41,.238),.006*sin(j))
        g.box('Counter',(x,y,z-6),(w*.9,5,7),(.54,.34,.2))
    g.basket(54,139,85,23,8)
    for j in range(3):
        x,y,z=54+(j-1)*9,138,96+2*(j%2)
        g.stone('Bread',(x,y,z),(8,18,5),(.92,.56,.219),15,.91)
        for i in range(-2,3):
            g.cord('Bread',[(x+t,y+4.5*i+t*.4,z+4.9-.03*t*t-i*i*.23) for t in range(-4,5)],.53,(.46,.232,.069))
    for j in range(13):
        g.cord('Twine',[(441+16*cos(tau*k/36+j),-193+12*sin(tau*k/36+j),68.5+j*1.49+.87*sin(k*.41+j)) for k in range(37)],1.12,(.94,.72,.38))
    g.cord('Twine',[(456,-193,86),(460,-206,77),(460,-220,68),(459,-225,46),(472,-228,31)],.88)
    # Fish together on a reed mat across the basket rim.
    z=g.ground(1300,-241)+47
    for k in range(-12,13):
        g.tube('Mat',(1272,-241+k*1.8,z),(1328,-241+k*1.8,z),.96,c=(.67,.45,.19))
    for i in range(4):
        y=-257+i*10
        def fish(a,v):
            r=sin(v*pi)**.66
            p=g.plus((1300,y,z+5),g.rot((41*(v-.5),4.7*r*cos(a*tau),5.7*r*sin(a*tau)),pi*(i%2)))
            col=g.tint((.40,.5,.48),(.98+.65*cos(a*tau))*(.83+.18*sin(v*64)))
            return (*p,v,a,col)
        g.patch('Catch',20,20,fish)
        sign=1-2*(i%2)
        g.stone('Catch',(1300-14*sign,y,z+9),(1.24,1.24,.82),(.02,.017,.013))
        g.quad('Catch',(1300+15*sign,y-1,z+5),(1300+23*sign,y-5,z+5),(1300+21*sign,y+5,z+6),(1300+16*sign,y+1,z+5),(.20,.27,.25))
    # Repair a torn panel on the front of the existing rack.
    for i in range(3):
        y=377+i*25
        name='Lashing'+str(i+1)
        g.cord(name,[(1174,y,163),(1173,y+24,136),(1174,y,111),(1174,y+24,90)],1.65,(.9,.61,.25))
        g.stone(name,(1173,y+24,136),(2.7,3.6,3.4),(.74,.5,.21))
    for name,data in g.groups.items():
        m={'Counter':'Wood','Weave_Reed':'Reed','Mat':'Reed','Twine':'Rope','Bread':'Mud'}.get(name,'Botanical')
        mat=u.load_asset('/Game/Galilee/Surfaces/M_'+m)
        sm=b.mesh(name,data,folder+'/Errand/SM_'+name)
        sm.set_material(0,mat)
        assert b.lib.save_loaded_asset(sm,False)
        actor=b.spawn(u.StaticMeshActor,'Errand_'+name)
        actor.static_mesh_component.set_static_mesh(sm)
        actor.set_editor_property('tags',[u.Name(name)])
        if name!='Counter':actor.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        if name.startswith('Lashing'):actor.set_actor_hidden_in_game(True)
    u.log('GALILEE errand props ready')
