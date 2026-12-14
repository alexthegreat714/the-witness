"""Galilean rowing boat and seated oarsman. +X is bow, +Y starboard, cm.

All parts share the hull's origin at the waterline except each oar, which
rotates locally at its own rowlock. Arm landmarks match the runtime IK.
"""
from math import cos, sin, pi, tau, isfinite
from random import Random
from collections import defaultdict
import galilee_model as g
from galilee_model import box, tube, patch, cord, tint, plus
from harbor_people import HEAD, ell, link, mix

PIVOTS = {'OarL_Wood': (-38, -76, 47), 'OarR_Wood': (-38, 76, 47)}
WOOD, ROPE, REED = 'Skiff_Wood', 'Skiff_Rope', 'Skiff_Reed'
ROWER = 'Rower_Botanical'
HEMP = (.94, .71, .42)
TAR = (.19, .15, .13)
CEDAR = (.95, .68, .42)


def timber(side, t, h, inset=0):
    """Sweep a flared section up and out at bow and stern."""
    run = abs(t)
    beam = 2.7 + 73.5 * (1 - run**2.2)**.72 * sin(h * pi / 2)**.94
    return ((192 + 35*h)*t, side*(beam + inset),
            -25 + h*63 + run**3*(19 + 4*t))


def hull():
    rng = Random(1702)
    for s in (-1, 1):
        # Shell planks with projecting lap, dark underside and calking seam.
        for i in range(8):
            color = tint(CEDAR, rng.uniform(.68, 1.04)) if i >= 3 else TAR
            if i == 6:
                color = (.11, .39, .46)
            start = rng.random()
            def board(u, v):
                p = timber(s, 2*u-1, (i+v)/8, (1-v)*1.38)
                return (*p, start+2.5*u, (i+.09+v*.79)/13)
            patch(WOOD, 44, 3, board, color, reverse=s > 0)
            patch(WOOD, 44, 1, lambda u,v: timber(s, 2*u-1, i/8, 1.38-1.72*v),
                  tint(color, .48), (2.5,.018), s > 0)
        for h, radius, color in [(1, 3.6, CEDAR), (.75, 1.35, (.99,.86,.64)),
                                (.85, .9, (.91,.72,.42)), (.42, 1.9, TAR)]:
            cord(WOOD, [timber(s, j/22-1, h) for j in range(45)], radius, color, 7)
        for k in range(-6, 7):
            cord(WOOD, [timber(s, k/7, h/9, -2.1) for h in range(10)], 3.25,
                 (.54, .36, .19), 6)
            # Dark heads of the pegs securing the sheer plank to the ribs.
            ell(WOOD, timber(s, k/7, .932, 1), (.86,.88,.9), TAR, 5)
        # Paired thole pins and lashing.
        for x in (-42.7, -33.3):
            tube(WOOD, (x,s*76,33), (x,s*76,56), 1.85, 1.44, CEDAR, 10)
        for z in (51, 53):
            cord(ROPE, [(-38+6.6*cos(j*pi/9), s*76+2.6*sin(j*pi/9), z)
                        for j in range(19)], 1.09, HEMP, 5)
        # Curved stem and stern posts. Keel closes the gap between garboards.
        top = timber(s, s, 1)[2] + 5
        tube(WOOD, (192*s,0,timber(s,s,0)[2]-2), (230*s,0,top), 5.1, 4.9, CEDAR, 10)
        ell(WOOD, (230*s,0,top), (4.9,4.9,2.8), CEDAR, 10)
        for k in range(4):
            cord(ROPE, [(226*s+5*cos(a), 5*sin(a), top-4-1.85*k)
                        for a in (j*pi/9 for j in range(19))], 1., HEMP)
    cord(WOOD, [(192*t, 0, -24+abs(t)**3*(19+4*t))
                for t in (j/22-1 for j in range(45))], 4.65, TAR, 8)
    # Flat footboards and three pairs of cross planks.
    for i in range(-5, 6):
        length = (192,188,176,161,145,117)[abs(i)]
        box(WOOD, (0, 9.36*i, 3), (length*2, 9.23, 4),
            tint(CEDAR,rng.uniform(.51,.86)), tile=125)
    for center, width, z in [(-111,106,27),(4,144,26),(106,111,27)]:
        for delta in (-7,7):
            box(WOOD, (center+delta,0,z), (width-7*abs(delta/7+center/111),13.6,4),
                tint(CEDAR,rng.uniform(.89,1.13)), pi/2, 183)
        for s in (-1,1):
            box(WOOD, (center,s*width*.39,15), (14,4,22), (.48,.32,.18))
    box(WOOD, (-66,0,8.6), (58,6,7.2), CEDAR, pi/2)


def oars():
    for s, name in [(-1,'OarL_Wood'),(1,'OarR_Wood')]:
        # A flattened leaf blade with raised spine, tapering to a fine edge.
        profile = [(-66, .18,.18),(-65.8,2.17,2.17),(-63,2.04,2.04),
                   (-49,1.82,1.82),(-46,2.62,2.62),(-28,2.98,2.98),
                   (4,2.74,2.74),(99,2.54,2.54),(130,2.26,2.26),
                   (141,2.18,4.49),(154,1.97,7.97),(180,1.59,10.4),
                   (193,1.28,10.1),(197,.83,8.7),(198,.17,.25)]
        def blade(u, v):
            y, r, w = profile[round(v*(len(profile)-1))]
            rib = 1 - (.43 if y > 140 else 0)*abs(sin(u*tau))**.6
            return (cos(u*tau)*r*rib, s*y, w*sin(u*tau),
                    y/151, .053*u, tint(CEDAR,.72 if y > 158 else 1.05))
        patch(name, 18, len(profile)-1, blade, reverse=s > 0)
        for j in range(9):
            y = s*(j-4)*1.26
            tube(name, (0,y-.63,0), (0,y+.63,0), 3.38, 3.28, TAR, 10)
        for y in (113,117):
            tube(name, (0,s*y,0), (0,s*(y+2),0), 2.6, 2.6, (.16,.42,.5), 10)


def cargo():
    # Storage jar at the forward thwart. Tie it between a cleat and bench.
    g.jar(72,-26,5,44,(.99,.51,.26))
    for j in range(2):
        cord(ROPE, [(72+14.3*cos(i*pi/14),-26+14.3*sin(i*pi/14),29+j*2.1)
                    for i in range(29)], 1.15, HEMP)
    cord(ROPE, [(77,-39,30),(102,-46,30),(103,-48,23),(90,-42,23),(75,-40,32)], 1.3)
    # Painter laid in an unbroken spiral. A loose end climbs up the stem.
    def coil(t):
        a = 13*pi*t
        r = 8+18*t
        return (53+r*cos(a),19+.91*r*sin(a),6.7+.42*sin(3*a))
    cord(ROPE, [coil(j/185) for j in range(186)], 1.49, HEMP, 7)
    cord(ROPE, [coil(1),(27,9,7),(39,-2,8),(69,3,18),(97,10,31),
                (117,9,31),(157,6,27),(195,5,39),(225,3,54)], 1.48, HEMP, 7)
    # Gathered net folded over the aft bench and dotted with small corks.
    def point(u,v):
        x = -173+89*u + 3*sin(4*v+5*u)
        y = (v-.5)*(48+38*u)+2*sin(7*u+5*v)
        z = 16+17*min(1,max(0,(x+158)/31))+5*sin(12*v+6*u)+4*cos(18*v+u)
        return (x,y,max(31 if -128<x<-91 else 8, z))
    for i in range(22):
        cord(REED, [point(i/21,j/18) for j in range(19)], .49, (.79,.63,.42), 4)
    for j in range(19):
        cord(REED, [point(i/21,j/18) for i in range(22)], .54, (.63,.47,.26), 4)
    cord(ROPE, [point(i/21,.81) for i in range(22)], 1.1, HEMP)
    for i in range(8):
        ell(REED, plus(point((.4+i)/8,.81),(0,0,1.8)), (4.8,3.,3.2), (.97,.53,.24),8)


def rower():
    # Natural linen, woven blue stripes and a warm umber waist sash.
    skin = (.43,.20,.094)
    hair = (.039,.019,.01)
    linen, blue = (.61,.49,.31), (.052,.113,.131)
    def cloth(u,v):
        x,rx,ry,z = [(3,14,18,29),(3,16,19,34),(3,15,19,38),
                     (3,12,17,43),(2,12,16,46),(0,14,18,51),
                     (-3,14,19,66),(-5,12,21,74),(-6,11,21,77),
                     (-7,8,15,81),(-8,6,6,83)][round(v*10)]
        t = tau*u
        pleat = .65*sin(18*t+v*5)+.51*cos(11*t+v*6)+.57*sin(t*7-v*4)
        col = blue if .47<abs(sin(t))<.61 or v>.98 else linen
        return (x+(rx+pleat)*cos(t), (ry+pleat)*sin(t), z+sin(4*t+v),
                u,v,tint(col,.85+.125*pleat))
    patch(ROWER,80,10,cloth)
    for j in range(6):
        cord(ROWER, [(2+13.65*cos(t),17.75*sin(t),42+j*1.07+sin(t*2+.12*j))
                     for t in (k*pi/17 for k in range(35))], .82, (.25,.088,.032))
    for s, letter in [(-1,'L'),(1,'R')]:
        hip, knee, ankle = (3,11*s,36),(-39,13*s,32),(-50,14*s,11)
        link(ROWER, hip, knee, [9,10,10,10,9,9.4,9.8], linen, 26,.085)
        link(ROWER, mix(hip,knee,.90), mix(hip,knee,.95), [10,10], blue, 26,.085)
        ell(ROWER,knee,(6.9,6.25,6.75),skin)
        link(ROWER,knee,ankle,[5.4,5.8,5.2,3.2,3],skin)
        ell(ROWER,plus(ankle,(-5,0,-1.97)),(12,4.67,3.92),skin,16)
        ell(ROWER,plus(ankle,(-5,0,-4.89)),(12.6,5.,1.23),(.1,.04,.02),14)
        # Runtime C++ tracks these three joint positions, in hull coordinates.
        upper = 'Upper'+letter+'_Botanical'
        lower = 'Lower'+letter+'_Botanical'
        shoulder, elbow, grip = (-6,18*s,77),(-5,27*s,49),(-38,19*s,47)
        ell(upper,shoulder,(8.4,8.23,7.45),linen,17)
        link(upper,shoulder,elbow,[5.,5.6,5.1,4.19],skin)
        link(upper,shoulder,mix(shoulder,elbow,.72),[8.32,8.55,8.25,8.,8.6],linen,26,.077)
        link(upper,mix(shoulder,elbow,.62),mix(shoulder,elbow,.68),[8.66,8.81],blue,26,.077)
        ell(lower,elbow,(4.4,4.25,4.18),skin)
        link(lower,elbow,grip,[4.23,5.12,4.6,3.48,2.65,2.92],skin,15)
        ell(lower,plus(grip,(1,0,1)),(4.28,5.16,3.62),skin)
        for i in range(4):
            cord(lower,[plus(grip,(x,i*1.86-2.71,z))
                        for x,z in [(1,3),(-1.96,2.87),(-3.19,.31),(-2.3,-2.06)]],
                 1.02,tint(skin,1-.05*(i%2)),7)
        cord(lower,[plus(grip,(3,-s*3.7,.41)),plus(grip,(1,-s*4.4,-2.3)),
                    plus(grip,(-1,-s*3.34,-2.6))],1.47,skin,7)
    tube(ROWER,(-7,0,76),(-10,0,93),6.11,5.72,skin,17)
    # The same MakeHuman portrait geometry as the landing, with a light
    # headscarf tied over the hair. Its ends hang across the rower's back.
    def head(x,y,z):
        return (-9-.91*x-.13*z,-.91*y,82+.91*z-.13*x)
    verts,uv,col,faces = g.groups[ROWER]
    base = len(verts)
    for x,y,z in HEAD[0]:
        verts.append(head(x,y,z))
        uv.append((y/15,z/26))
        col.append(tint(skin,.61 if 13<z<16.7 and 1.3<abs(y)<5.1 else .85 if z<6.5 else 1.))
    faces.extend(tuple(i+base for i in f) for f in HEAD[1])
    for s in (-1,1):
        ell(ROWER,head(9.1,s*3.25,14.44),(1.12,1.14,.6),(.086,.047,.022),9)
        cord(ROWER,[head(10.9-abs(k)*.14,s*(3.35+k),16.12-.18*k*k)
                    for k in range(-2,3)],.47,hair)
    rng = Random(160)
    for j in range(57):
        ang = rng.uniform(.89,tau-.89)
        ell(ROWER,head(2+9.5*cos(ang),8*sin(ang),rng.uniform(9,16)),
            (1.77,1.51,rng.uniform(1.8,4.2)),tint(hair,rng.uniform(.56,1.6)),6)
    scarf = (.62,.53,.357)
    def crown(u,v):
        a = u*tau
        r = cos(v*1.556)*(1+.031*sin(26*a+v*4)+.025*sin(28*v+a*2))
        return head(2+13*r*cos(a),11*r*sin(a),17.8+13.17*sin(v*pi/2)+sin(2*a+v))
    patch(ROWER,38,16,crown,scarf)
    for z in (17.6,19.28,21.1):
        cord(ROWER,[head(2+12.81*cos(a),10.89*sin(a),z+1.49*sin(2*a+z*.31))
                    for a in (j*pi/23 for j in range(47))],
             1.24,blue if z==19.28 else scarf,7)
    def tail(u,v):
        return head(-9.85-13.6*v+1.12*cos(u*22+v*4),
                    (u-.5)*(17+6*v)+6*v,19-32*v+1.21*sin(6*u+v))
    patch(ROWER,23,12,tail,scarf)
    patch(ROWER,23,1,lambda u,v:plus(tail(u,.91+.045*v),(.2,0,0)),blue)


def build():
    """Isolate the eleven new components from other level recipes."""
    original = g.groups
    try:
        g.groups = defaultdict(lambda:([],[],[],[]))
        hull()
        cargo()
        g.groups['Skiff_Mud'] = g.groups.pop('Pot_Mud')
        oars()
        rower()
        return dict(g.groups)
    finally:
        g.groups = original


if __name__ == '__main__':
    original = g.groups
    meshes = build()
    assert g.groups is original and len(meshes)==11 and meshes==build()
    for label,(v,uv,c,faces) in meshes.items():
        assert len(v)==len(uv)==len(c) and faces
        assert all(isfinite(x) for buf in (v,uv,c) for p in buf for x in p)
        assert all(0 <= i < len(v) for tri in faces for i in tri)
        assert all(len(set(tri))==3 for tri in faces)
        print(label,len(faces),[(round(min(ax),1),round(max(ax),1)) for ax in zip(*v)])
    print(sum(len(data[3]) for data in meshes.values()),'triangles')
