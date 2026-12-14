"""Low herbs for Kinneret. World positions are UE centimetres. No engine dependency."""
from math import cos, sin, tau


def _shade(c, light):
    return (min(1., c[0]*light), min(1., c[1]*light), min(1., c[2]*light))


def plant(dst, x, y, z, height, angle, kind, color, rng, blossom=None):
    """Append two-sided geometry for one plant. All parts share the same wind pivot."""
    verts, uvs, colors, faces = dst
    phase = .013*x + .024*y
    r = rng.uniform
    h = float(height)
    root = (0., 0., -.055)
    def point(p, c):
        i = len(verts)
        verts.append((x+h*p[0], y+h*p[1], z+h*p[2]))
        uvs.append((phase, max(0., p[2])*.028*h))
        colors.append(c)
        return i

    def leaf(p, yaw, reach, rise, width, col, broad=False):
        # Fold the blade around a raised midrib. Its two sides may curl unequally.
        dx, dy = cos(yaw), sin(yaw)
        bank, sweep = r(-.52,.52), r(-.44,.44)
        arch = width*r(.35,.86)
        def at(f, side, lift, light):
            along = reach*f
            across = width*(side+sweep*f*f)
            return point((p[0]+dx*along-dy*across, p[1]+dy*along+dx*across,
                          p[2]+rise*f+lift+side*bank*width), _shade(col,light))
        a = at(0.,0.,0.,.38)
        f = r(.36,.49) if broad else r(.44,.64)
        b = at(f,-r(.75,1.),arch*.65,.74)
        v = at(f,0.,arch,1.11)
        c = at(f,r(.75,1.),arch*.63,.89)
        faces.extend(((a,v,b),(a,c,v)))
        if broad:
            # Outer lobes and a soft notch on the shoulder of each mature leaf.
            l = at(r(.72,.81),-r(.61,.88),arch*.43,.96)
            w = at(.81,0.,arch*.67,1.05)
            t = at(r(.70,.82),r(.67,.96),arch*.28,.86)
            faces.extend(((b,v,l),(l,v,w),(v,c,t),(v,t,w)))
            b,v,c = l,w,t
        tip = at(1.,0.,0.,1.01)
        faces.extend(((b,v,tip),(v,c,tip)))

    def stem(p, mid, end, yaw, width, col):
        # The elbow follows the leaf nodes; the triangular stem reads from every side.
        for j,(where,size,gain) in enumerate(((p,1.,.38),(mid,.76,.73),(end,.38,1.))):
            b = len(verts)
            for i in range(3):
                a = yaw + tau*i/3
                point((where[0]+width*size*cos(a),where[1]+width*size*sin(a),
                       where[2]), _shade(col,gain*(.79+.16*i)))
            if j:
                for i in range(3):
                    l, k = b+i, b+(i+1)%3
                    faces.extend(((l-3,l,k-3),(k-3,l,k)))

    if kind == 'rosette':
        n = rng.randint(5,8)
        for j in range(n):
            f = j/(n-1)
            yaw = angle + j*2.39996 + r(-.25,.25)
            reach = r(.84,1.13)*(1.-.56*f)
            leaf(root,yaw,reach,r(.32,.48)+.53*f,r(.19,.30)*(1.-.34*f),
                 _shade(color,r(.69,1.09)*(.79+.23*f)),True)
        return

    if kind == 'scrub':
        # Grey undersides peek out from woody sprays. Inside branches grow taller.
        twig = (.107,.069,.036)
        n = rng.randint(4,6)
        for j in range(n):
            f = j/(n-1)
            yaw = angle + 2.39996*j + r(-.32,.32)
            reach = r(.56,.85)*(1.-.75*f)
            rise = r(.37,.53)+.32*f
            mid = (.52*reach*cos(yaw-.22),.52*reach*sin(yaw-.22),rise*.44)
            end = (reach*cos(yaw),reach*sin(yaw),rise)
            stem(root,mid,end,yaw,r(.020,.029),twig)
            leaves = rng.randint(4,7)
            for k in range(leaves):
                a = (k+r(.2,.85))/leaves
                origin = tuple(mid[i]+a*(end[i]-mid[i]) for i in range(3))
                leaf_angle = yaw + (1 if k%2 else -1)*r(.62,1.92)
                hue = tuple(v*.71+.29*d for v,d in zip(color,(.187,.217,.158))) if k%3 else color
                leaf(origin,leaf_angle,r(.17,.32),r(.044,.19),r(.048,.096),
                     _shade(hue,r(.64,1.09)*(.76+.25*a)))
        return

    if kind != 'flower':
        raise ValueError('Unknown verge plant '+repr(kind))
    # Flower heads are cupped, with a darker disk and irregular curled petals.
    tint = blossom or rng.choice(((.59,.53,.382),(.67,.59,.466),(.53,.281,.029),(.31,.148,.260)))
    n = rng.randint(2,3)
    for j in range(n):
        yaw = angle + tau*j/n + r(-.33,.33)
        reach, high = r(.20,.50),r(.61,.87) if j else r(.88,.97)
        dx, dy = cos(yaw), sin(yaw)
        mid = (dx*reach*.31,dy*reach*.31,.46*high)
        end = (reach*dx,reach*dy,high)
        stem(root,mid,end,yaw,r(.008,.013),color)
        for sign in (-1,1):
            leaf(mid,yaw+sign*r(1.,1.63),r(.20,.33),r(.09,.24),r(.044,.086),
                 _shade(color,r(.73,1.04)))
        width = r(.043,.071) if blossom else r(.063,.107)
        for k in range(6):
            a = yaw + k*tau/6
            def petal(dist,side,zoff,c):
                return point((end[0]+width*(dist*cos(a)-side*sin(a)),
                              end[1]+width*(dist*sin(a)+side*cos(a)),
                              high+width*zoff), c)
            base = petal(0.,0.,0.,_shade(tint,.51))
            l = petal(.69,-.34,.18,_shade(tint,.91))
            tip = petal(r(.85,1.13),0.,r(.06,.44),_shade(tint,1.11))
            k2 = petal(.66,.34,.14,tint)
            faces.extend(((base,k2,tip),(base,tip,l)))
        centre = point((end[0],end[1],high+.33*width),(.54,.265,.021))
        nodes = [point((end[0]+width*.31*cos(a),end[1]+width*.31*sin(a),high+.072*width),
                       (.25,.09,.012)) for a in (0.,tau/4,tau/2,tau*.75)]
        for k in range(4):
            faces.append((centre,nodes[(k+1)%4],nodes[k]))


if __name__=='__main__':
    from math import hypot, isfinite
    from random import Random
    rng=Random(626)
    for kind,limit in [('rosette',1.25),('scrub',1.25),('flower',.70)]:
        count=0
        radii=[]
        for _ in range(500):
            dst=([],[],[],[])
            x,y,z=rng.uniform(-2050,2120),rng.uniform(-1150,1468),rng.uniform(-30,10)
            height=rng.uniform(7,40)
            plant(dst,x,y,z,height,rng.uniform(0.,tau),kind,(.35,.32,.11),rng)
            vs,uv,cs,fs=dst
            count+=len(fs)
            assert len(vs)==len(cs)==len(uv)
            assert all(isfinite(v) for p in vs+uv+cs for v in p)
            assert all(0<=s<=1 for c in cs for s in c)
            assert all(abs(u-(.013*x+.024*y))<1e-7 and abs(v-max(0.,p[2]-z)*.028)<1e-7
                       for (u,v),p in zip(uv,vs))
            assert min(p[2] for p in vs)<z<max(p[2] for p in vs)
            radii.append(max(hypot(a-x,b-y)/height for a,b,c in vs))
            for i,j,k in fs:
                a,b,c=vs[i],vs[j],vs[k]
                u,v,w=[l-m for l,m in zip(b,a)]
                p,q,r=[l-m for l,m in zip(c,a)]
                assert (v*r-w*q)**2+(w*p-u*r)**2+(u*q-v*p)**2>1e-12
        print(kind,count/500,'triangles, radius/height mean',round(sum(radii)/500,3),
              'max',round(max(radii),3))
        assert max(radii)<=limit
