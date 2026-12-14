"""Bake an Arbel pack donkey. Coordinates and parts match Donkey.inl.
Run with desktop Python to validate. Only run_shore.py launches the UE bake.
"""
from math import sin, cos, pi, tau, exp, isfinite, sqrt
from random import Random
from pathlib import Path
import hashlib
import sys

sys.path.insert(0,str(Path(__file__).resolve().parent))
from night_props import batch
from galilee_model import patch, cord, plus, tint, tube, unit, cross
from harbor_people import ell, mix, sub, scale

F='Botanical'
BAY=(.154,.119,.087)
SILVER=(.402,.349,.279)
DUN=(.218,.176,.132)
SEAL=(.049,.035,.026)
INK=(.014,.011,.009)
HIDE=(.121,.052,.022)
BRASS=(.431,.233,.063)
FLAX=(.77,.61,.37)
LEVEL='/Game/FirstCatch/Kinneret'


def loft(points,widths,depths,paint,steps=28):
    """Tapered loft along an XZ spine. Rings have their own tangent frame."""
    def sample(u,w):
        k=round(w*(len(points)-1));t=u*tau
        axis=unit(sub(points[min(len(points)-1,k+1)],points[max(0,k-1)]))
        bulge=cross(axis,(0,1,0))
        p=plus(points[k],plus(scale(bulge,sin(t)*depths[k]),(0,widths[k]*cos(t),0)))
        color=paint(k,t,p) if callable(paint) else paint
        return (*p,u,w,color)
    patch(F,steps,len(points)-1,sample)


def body():
    # Broad haunches and a tighter chest. Pale underbelly and a dark cross
    # crossing the withers. Coat variation follows the direction of growth.
    pts=[(-65,0,92),(-63,0,92),(-59,0,92),(-52,0,91),(-42,0,90),
         (-33,0,89),(-22,0,88),(-9,0,87),(0,0,87),(14,0,88),
         (27,0,90),(34,0,91),(39,0,91),(43,0,91),(50,0,89),
         (55,0,89),(59,0,89),(61,0,90)]
    def coat(k,t,p):
        a=sin(t)
        stripe=1-.61*exp(-32*(a-1)**2)-.38*exp(-.21*(p[0]-39)**2)*max(0.,a)
        return tint(mix(DUN,SILVER,max(0.,-a)**4),stripe*(.92+.035*sin(t*13+k)))
    loft(pts,[.12,11,16,20,21,19,21,23,24,24,22,22,22,21,19,15,11,.12],
        [1,12,18,22,24,23,23,25,26,27,25,25,25,24,21,17,11,1],coat,42)


def neck():
    pts=[(36,0,92),(42,0,98),(48,0,104),(55,0,111),(61,0,119),
         (66,0,126),(70,0,133),(74,0,138),(77,0,139)]
    loft(pts,[17,17,16,14,12,11,10,8,3],[20,21,20,18,16,14,12,9,3],
        lambda k,t,p:tint(DUN,.88+.15*cos(t*2)+.039*sin(k+t*47)),36)
    rng=Random(9147)
    for j in range(128):
        a=j/127
        root=(31+36*a,rng.uniform(-1.7,1.7),110+30*a)
        end=plus(root,(-rng.uniform(2.,6.),rng.uniform(-1.4,1.4),5.+rng.uniform(0,2.9)))
        tube(F,root,end,.79,.05,tint(SEAL,rng.uniform(.43,1.2)),5)


def head():
    pts=[(71,0,135),(73,0,135),(77,0,134),(82,0,131),(86,0,126),(90,0,121),
         (94,0,115),(99,0,109),(103,0,104),(106,0,100),(108,0,98),(109,0,97)]
    def face(k,t,p):
        base=mix(DUN,SILVER,min(1.,max(0,(k-5)/3.)))
        return tint(base,.95+.06*sin(3*t)-.09*cos(7*t+k))
    loft(pts,[4,8,11,12,11,10,9,8.2,8.7,9.1,7,.73],
        [9,12,14,15,13,11,9,8.7,8.5,8.2,6,.67],face,40)
    for side in (-1,1):
        # Bony cheek, pale orbit, rimmed eyes with long horizontal pupils.
        ell(F,(80,side*5.7,124),(8.8,6.5,10.8),BAY,20)
        ell(F,(85.5,side*10.1,131),(5.3,1.94,4.2),SILVER,22)
        for k,size,col in [(0,(3.55,1.06,2.31),SEAL),(1,(2.76,1.1,1.94),(.094,.051,.018)),
                           (2,(1.98,.62,.69),INK)]:
            ell(F,(85.72,side*(11.53+k*.42),131),size,col,20)
        ell(F,(86.25,side*13.01,131.62),(.41,.15,.24),(.85,.82,.72))
        for edge in (-1,1):
            cord(F,[(85.5+3.35*cos(a*pi/14),side*(11.54+.7*sin(a*pi/14)),
                131+.36*cos(a*pi/14)+edge*2.06*sin(a*pi/14)) for a in range(15)],
                .47 if edge==1 else .28,SEAL,6)
        ell(F,(108,side*5.2,102),(4.4,3.04,3.7),SILVER,18)
        ell(F,(110.3,side*6.81,102.4),(2.06,1.48,1.77),SEAL,18,side*.44)
        ell(F,(111,side*7.,102.5),(1.36,1.47,1.07),INK)
        cord(F,[(99,side*6.6,98),(103,side*7.9,96),(107,side*6,94.8),(110,side*3.,94.6)],
             .41,SEAL,6)
        # Crownpiece, cheeks, paired brass rings, a short knotted lead.
        cord(F,[(70,side*7,141),(75,side*11.7,136),(79,side*12.65,129),
                (85,side*12.4,121),(95,side*9.7,111),(99,side*9,108)],.88,HIDE,8)
        for x,y,z in [(79,12.8,129),(99,9,108)]:
            cord(F,[(x+1.79*cos(t*tau/14),side*y,z+1.79*sin(t*tau/14)) for t in range(15)],
                 .38,BRASS,6)
        cord('Rope',[(99,side*9.8,107),(95,side*10,101),(89,side*9,100),
                     (84,side*7.,103),(81,side*4.,110)],.46,FLAX,6)
    for r in (-1.02,1.02):
        cord(F,[(99+r+6.8*sin(j*tau/28),9.03*cos(j*tau/28),
                 109-r+5.5*sin(j*tau/28)) for j in range(29)],.92,HIDE,7)
    ell(F,(105,0,94.9),(5.88,6.5,2.45),(.258,.209,.151),16)


def ear(side):
    p=[(72-.43*k,side*(5+.9*k),144+3*k) for k in range(9)]
    widths=[2.05,2.64,3.28,3.7,3.85,3.49,2.76,1.65,.25]
    def shade(k,t,pos):
        if k>=7:return SEAL
        if 0<k<7 and sin(t)<-.62:return (.266,.154,.112)
        return tint(DUN,.85+.15*cos(2*t))
    loft(p,widths,[2.3,2.3,2,1.8,1.64,1.31,1.15,.74,.19],shade)
    for edge in [-1,1]:
        cord(F,[(x+1.25,y+edge*.76*widths[k],z) for k,(x,y,z) in enumerate(p[:-1])],
             .43,SILVER,6)


def tail():
    cord(F,[(-60,0,105),(-67,0,97),(-71,1,83),(-74,2,71),(-76,2,58)],2.46,BAY,12)
    rng=Random(122)
    for j in range(91):
        a=tau*j/91
        base=(-76+1.6*cos(a),2+1.6*sin(a),63+rng.uniform(-1,4))
        tip=(-83+rng.uniform(-6,6),rng.uniform(-4,7),27+rng.uniform(-5,11))
        c=tint(SEAL,rng.uniform(.38,1.19))
        mid=plus(mix(base,tip,.54),(cos(a)*2.,3.+sin(a)*2.,0))
        tube(F,base,mid,.58,.63,c,4)
        tube(F,mid,tip,.63,.07,c,4)


def pack():
    def blanket(u,w):
        a=(w-.5)*pi*1.34
        x=-31+61*u
        radial=1+.015*cos(45*u+a)+.009*sin(32*w)
        p=(x,radial*27*sin(a),89+radial*27*cos(a)+1.04*sin(x*.16))
        selvedge=round(u*48) in (1,3,45,47) or round(32*w) in (1,3,29,31)
        return (*p,u*1.9,w*2.1,(.77,.46,.27) if selvedge else (.244,.115,.07))
    patch('Sail',48,32,blanket,reverse=True)
    for x in [-16,17]:
        cord(F,[(x,26.6*cos(t*tau/36),88+28.31*sin(t*tau/36)) for t in range(37)],1.67,HIDE,9)
    for side in (-1,1):
        def ring(t,w):
            return (22*(.84+.16*w)*cos(t),side*41+16.2*(.75+.25*w)*sin(t),73+37*w)
        patch('Rope',42,12,lambda u,w:ring(tau*u,w),tint(FLAX,.52),(3,1.1))
        for n in range(24):
            a=n*tau/24
            line=[ring(a,k/6) for k in range(7)]
            cord('Rope',line,.68,tint(FLAX,.91+.08*sin(n)),5)
        for k in range(17):
            def wicker(u,w):
                t=tau*u
                x,y,z=ring(t,k/16)
                d=.91+.41*cos(12*t+k*pi)+.7*cos(tau*w)
                return (*plus((x,y,z),(d*cos(t),d*sin(t),.84*sin(tau*w))),
                        5*u,.2*w,tint(FLAX,.76+.09*cos(tau*w)+.06*cos(t*12+pi*k)))
            patch('Rope',72,5,wicker)
        for y in (.0,1.):
            cord('Rope',[ring(j*tau/40,y) for j in range(41)],1.19,FLAX,7)
        # Linen-wrapped loads, overlapping lashings and a twisted carrying loop.
        for k in (-1,1):
            ell('Sail',(9*k,side*41,107),(11.3,13.8,9.7),(.77,.627,.431),20,.2*k)
            cord('Rope',[(10*k,side*(41+15*cos(pi*j/18)),108+9.6*sin(pi*j/18)) for j in range(19)],.62,FLAX)
            cord('Rope',[(21*k,side*41,110),(17*k,side*28,119),
                         (15*k,side*12,121),(17*k,0,119)],1.,FLAX)
        cord('Rope',[(-21*cos(pi*j/16),side*44,110+13*sin(pi*j/16)) for j in range(17)],1.02,FLAX,7)


def limb(index,part):
    front=1 if index<2 else -1
    y=-13 if index%2==0 else 13
    a=(front*42,y,86)
    b=(front*59,y,42)
    c=(front*42,y,8)
    def segment(start,end,profile,shade):
        points=[mix(start,end,n/(len(profile)-1)) for n in range(len(profile))]
        loft(points,profile,[r*1.09 for r in profile],shade,23)
    if part==0:
        ell(F,a,(15.4,10.2,19.4),BAY,22)
        segment(a,b,[12.2,12.6,11.5,9.5,6.4,5.,4.44,4.86],BAY)
        ell(F,b,(5.2,5.13,6.5),BAY,20)
    if part==1:
        segment(b,c,[4.77,4.3,3.59,3.03,2.93,3.26,4.,3.77],
                lambda k,t,p:tint(mix(BAY,SILVER,k/9.),.91+.12*cos(t*2)))
        ell(F,c,(4.54,4.1,5.73),DUN,20)
    if part==2:
        def hoof(u,w):
            z=(0,.69,1.87,5.32,6.45,7.91)[round(w*5)]
            t=tau*u
            return (c[0]+1.96+(6.79-1.53*w)*cos(t)-2*w,y+(5.25-w)*sin(t),z,
                    u,w,tint(SEAL,.72+.22*w+.18*sin(24*t)))
        patch(F,28,5,hoof)
        ell(F,plus(c,(.2,0,-.84)),(5.68,4.85,1.2),BAY)


def build():
    out={}
    for i in range(19):
        with batch() as group:
            if i<7:
                (body,neck,head,lambda:ear(-1),lambda:ear(1),tail,pack)[i]()
            else:
                limb(*divmod(i-7,3))
        out[f'ArbelDonkey{i:02d}']=dict(group)
    return out


def validate(parts):
    all_pts=[]
    tris=0
    assert len(parts)==19
    for tag,meshes in parts.items():
        assert meshes
        for name,(p,t,c,f) in meshes.items():
            assert len(p)==len(t)==len(c) and len(f)>0
            assert all(isfinite(x) for seq in [p,t,c] for v in seq for x in v)
            assert all(0<=x<=1 for rgb in c for x in rgb)
            assert all(len(set(tri))==3 and min(tri)>=0 and max(tri)<len(p) for tri in f)
            tris+=len(f)
            all_pts.extend(p)
    bounds=[(round(min(axis),1),round(max(axis),1)) for axis in zip(*all_pts)]
    assert bounds[2][0]==0 and 166<bounds[2][1]<175
    # Test distance-driven stance and swing at the limits of the body bob.
    for n in range(360):
        cycle=n/360
        w=max(0.,(cycle-.575)/.425)
        advance=92*(.2875-cycle+w*w*(3-2*w))
        for side in (-1,1):
            span=sqrt((abs(advance)+1.)**2+(78+1.99*side-12*sin(w*pi)**2)**2+3**2)
            assert span<sqrt(44**2+17**2)+sqrt(34**2+17**2),span
    print('Arbel donkey',len(all_pts),'vertices',tris,'triangles',bounds)


def install(u,parts):
    import galilee_build as b
    assert b.level.load_level(LEVEL)
    existing={a.get_actor_label():a for a in b.actors.get_all_level_actors()
              if a.get_actor_label().startswith('ArbelDonkey')}
    saved=set()
    for tag,meshes in parts.items():
        for name,data in meshes.items():
            label=tag+'_'+name
            material=u.load_asset('/Game/Galilee/Surfaces/M_'+name)
            assert material,label
            digest=hashlib.sha256(repr(data).encode('ascii')).hexdigest()[:12]
            path='/Game/FirstCatch/Market/Meshes/SM_'+label+'_'+digest
            sm=b.mesh(label,data,path)
            sm.set_material(0,material)
            assert b.lib.save_loaded_asset(sm,False)
            a=existing.get(label) or b.spawn(u.StaticMeshActor,label)
            assert isinstance(a,u.StaticMeshActor)
            a.modify()
            c=a.static_mesh_component
            c.modify()
            c.set_mobility(u.ComponentMobility.MOVABLE)
            a.set_actor_location_and_rotation(u.Vector(0,0,-500),u.Rotator(roll=0,pitch=0,yaw=0),False,True)
            a.set_editor_property('tags',[u.Name(tag)])
            a.set_actor_hidden_in_game(True)
            a.set_actor_enable_collision(False)
            c.set_static_mesh(sm)
            c.set_material(0,material)
            c.set_collision_profile_name('NoCollision')
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            assert not a.get_actor_enable_collision() and u.Name(tag) in a.get_editor_property('tags')
            assert c.get_editor_property('mobility')==u.ComponentMobility.MOVABLE
            assert c.get_material(0)==material and c.get_editor_property('static_mesh')==sm
            saved.add(label)
    assert not existing.keys()-saved
    assert b.level.save_current_level()
    u.log('CHECK Arbel donkey installed, 19 joints, '+str(len(saved))+' meshes')


if __name__=='__main__':
    groups=build()
    validate(groups)
    try:
        import unreal
    except ImportError:
        assert build()==groups
        print('Arbel geometry deterministic. Leg reach checked across 360 gait samples.')
    else:
        install(unreal,groups)
