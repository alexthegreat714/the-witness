"""Capernaum costumes. Bake with CPython. Call install() inside Unreal."""
from pathlib import Path
from math import sin, cos, pi, tau, exp, sqrt, tanh
import hashlib, pickle
BANK=Path(__file__).parent/'baked/loom.bin'
DEST='/Game/FirstCatch/Banks/Loom'
DYES=[
 ((.275,.085,.046),(.648,.474,.292),(.118,.051,.032)),
 ((.094,.144,.137),(.165,.122,.091),(.060,.068,.054)),
 ((.229,.146,.078),(.048,.116,.143),(.106,.042,.025)),
 ((.415,.333,.215),(.268,.131,.062),(.172,.057,.030)),
 ((.408,.371,.272),(.065,.110,.139),(.077,.097,.121))]
def grad(x,xs,ys):
    for i in range(1,len(xs)):
        if x<=xs[i]:
            s=(x-xs[i-1])/(xs[i]-xs[i-1])
            return ys[i-1]+s*(ys[i]-ys[i-1])
    return ys[-1]
def dye(c,k):return tuple(min(.95,max(.004,q*k)) for q in c)
def mix(a,b,s):return tuple(x+(y-x)*s for x,y in zip(a,b))
def gauss(x):return exp(-x*x)
def outfit(i,original):
    import market_people as m
    import galilee_model as g
    import numpy as np
    hue,wrap,band=DYES[i]
    light=(.615,.477,.319)
    key='woven'
    size=m.SIZES[i]
    out={}
    def panel(role,n,k,fn,reverse=False):
        with m.collect() as group:
            g.patch(key,n,k,fn,reverse=reverse)
            part=out.setdefault(role,([],[],[],[]))
            p,uv,c,f=group[key]
            off=len(part[0])
            part[0].extend(tuple(float(r)*size for r in q) for q in p)
            part[1].extend(uv)
            part[2].extend(c)
            part[3].extend(tuple(t+off for t in q) for q in f)
    width=m.WIDTH[i]
    hem=(13,14,32,38,48)[i]
    def sew(u,z):
        a=(u-.5)*tau
        h=(z-hem)/(145-hem)
        j=[hem,hem+6,70,86,94,97,101,104,108,118,128,134,138,141,143,145]
        dep=grad(z,j,[19,19,17,14,12,11.5,12.6,14.9,13.5,14,14.9,13.2,11,9,8,6.25])
        rad=grad(z,j,[25,25,22.5,19,17,16.5,17.3,20,19.2,19.4,20,22,22,19,15,8])*width
        # Off-axis pleats deepen below the waist cord. Break up the folds with
        # diagonal valleys from the belt, shoulder and armholes.
        b=a+.031*sin(z*.125+i)+.033*cos(4*a+.069*z)
        fine=sin(13*b+i+.48*sin(4*a))+.48*sin(23*b+.84*cos(z*.064))+ .28*cos(36*b+2*i)
        pinch=.45*sin(.43*z+3*sin(3*a)+i)+.26*cos(.8*z+6*cos(2*a-i))
        t=(1.34-.89*h)*fine + pinch*gauss((z-109)/18) + .62*sin(5*a-2*h+i)
        t*=1-.84*gauss((z-96)/4)
        t*=1-.79*gauss((z-145)/6)
        t-=.57*gauss((z-107-2*sin(5*a))/1.15)
        drop=(.8*sin(4*a+i)+1.13*cos(3*a-2*h))*(1-h)+.64*sin(2*a+i)
        drop-=5.7*gauss(a/.49)*gauss((z-145)/5)
        q=m.spine(i,z)
        shade=1.+.096*t+.021*sin(12*a+41*h+i)
        col=hue
        # Narrow woven clavi flanking the shoulder, with bound selvedges.
        idx=abs(round(a*144/tau))
        if i in (2,4) and idx in (11,12,13,59,60,61):
            col=band if idx in (12,60) else mix(hue,band,.57)
        if i in (0,1) and idx in (10,62):col=mix(hue,band,.73)
        if z>=143:col=band if z<144.9 else mix(light,band,.57)
        if z<=hem+4.2:col=band if z<=hem+2 else mix(hue,light,.37)
        if z<=hem+10:shade*=.79+.12*sin(6*a+i)
        return (q[0]+(dep+t)*cos(a),(rad+t)*sin(a),z+drop,u*3.2,(z-hem)/36,dye(col,shade))
    def part(name,rows):
        panel(name,144,len(rows)-1,lambda u,v:sew(u,rows[round(v*(len(rows)-1))]))
    part('Root',[hem,hem+.38,hem+1,hem+1.5,hem+2,hem+2.35,hem+2.85,hem+3.25,hem+3.96,hem+4.22,hem+4.9,*np.linspace(hem+6,97,23)])
    part('Body',list(np.linspace(93,141,33))+[142,142.78,143,143.55,144,144.6,145])
    # Turn the bias binding inward to meet the neck under the collar,
    # including at the bottom of the shallow front opening.
    def facing(u,v):
        x,y,z,s,t,col=sew(u,145.)
        x0=m.spine(i,145.)[0]
        r=1.-.76*v
        return (x0+(x-x0)*r,y*r,z+.37*sin(v*pi*2.)-1.52*v,
                s,t+v*.145,dye(mix(col,band,min(1.,v*4.)),1.-.49*v))
    panel('Body',144,7,facing)
    def sash(u,v):
        a=(u-.5)*tau
        w=.36*sin(7*v*pi+1.53*sin(a*3))+.37*cos(12*a+2*v)
        z=92.6+7.1*v+1.18*cos(2*a+i)+.29*sin(6*a)
        return (m.spine(i,z)[0]+(13.93+w)*cos(a),(18.9*width+w)*sin(a),z,3*u,v*.21,
            dye(band,.86+.29*w+.27*sin(pi*v)))
    panel('Body',110,16,sash)
    for k,side in enumerate((-1,1)):
        start,end=m.rig(i)[0][3+k::2][:2]
        axis=g.unit(np.subtract(end,start));left=g.unit(np.cross(axis,(0,1,0)));other=np.cross(axis,left)
        length=(25.,24.,21.,19.,24.)[i]+.6*side
        def sleeve(u,v):
            a=u*tau
            cap=min(1.,v/.21)*pi/2
            s=max(0.,(v-.21)/.79)
            corr=sin(7*a+.8*sin(3*s+i))+.51*cos(13*a+s*5)+.32*sin(19*a+5*s)
            ridge=.65*sin(15*s+1.95*sin(a*2)+.52*sin(5*a))+ .26*sin(27*s+1.9*cos(4*a))
            # Close-cut upper arm. Leave room around the elbow and ease the
            # crown into the shoulder seam instead of ballooning at the joint.
            rr=(.025+sin(cap))*(6.49+.38*s+.24*gauss((s-.51)/.34)
                                 +.32*corr+.53*ridge+.28*gauss((s-.808)/.05))
            rr-=.32*gauss((s-.864)/.028)
            zz=length*s-6.6*cos(cap)+.83*sin(3*a+.89)*s
            color=band if .886<v<.943 or v>.988 else light if .96<v<.98 else hue
            pt=[start[l]+zz*axis[l]+(cos(a)*left[l]+sin(a)*other[l])*rr for l in range(3)]
            return (*pt,1.52*u,v,dye(color,.88+.109*ridge+.066*corr))
        panel('Arm'+'LR'[k],58,48,sleeve)
    if i!=3:
        side=1 if i==2 else -1
        # Mantle follows a section through the body rather than an arch in
        # front of the shoulder. The fall relaxes away from the belt.
        def cut(u,v):
            d=2*u-1
            y=side*(12.6+d*(6.67 if i<2 else 5.96)+.54*sin(11*v+u)-3.98*abs(2*v-1)**1.4)
            way=[0,.2,.35,.415,.456,.5,.544,.585,.65,.8,1]
            z=grad(v,way,[78+2*i,106,126,137,141.7,143.4,141.,136.,124.,99.,67.+i*3])
            z-=1.63*d+.57*sin(7*u+i+v)+.19*sin(24*u-4*v)
            x=grad(v,way,[16.,14.,14.6,11.,7.,0.,-7.,-11.5,-14.,-15.,-18.3])
            folds=sin(u*26+1.8*sin(v*5+.44*i))+.39*sin(47*u+4*v)+.16*sin(87*u+11*v)
            thickness=.96+.69*folds-.66*d+.14*cos(v*61+2.2*cos(6*u))
            x+=(thickness-1.55*d)*tanh((.5-v)*16)
            z+=.64*thickness*gauss((v-.5)/.065)
            edge=round(min(u,1-u)*52)
            color=wrap
            if edge in (1,4) or round(v*74) in (1,3,71,73):color=band if i<2 else light
            if edge==0:color=dye(wrap,.61)
            return (m.spine(i,z)[0]+x,y,z,u*.39,v*4.56,dye(color,.90+.145*folds+.054*cos(73*v+u*6)))
        # Fit in shoulder cross sections. Unwrap the torso around the
        # acromion, then project the stole beyond the outermost layer.
        # Smooth the required lift, not the fabric, so pleats stay sharp.
        from scipy.ndimage import gaussian_filter
        from scipy.spatial import cKDTree
        base=np.array(m.spine(i,126.))
        def polar(p):
            x,y,z=(p-base).T
            return np.column_stack((17*np.arctan2(x,z),y)),np.hypot(x,z)
        layers=[]
        for part in ('Body','ArmL' if side<0 else 'ArmR'):
            xyz,t,col,f=out[part]
            xyz=np.array(xyz)/size
            layers.extend((xyz,xyz[np.array(f)].mean(1)))
        radius,r=polar(np.vstack(layers))
        cloth=[cut(k/52,j/74) for j in range(75) for k in range(53)]
        target=np.array([v[:3] for v in cloth])
        samples,initial=polar(target)
        nearby=cKDTree(radius).query_ball_point(samples,1.25)
        surface=np.array([max(r[group],default=0.) for group in nearby])
        deficit=np.maximum(0.,surface+.71-initial)
        deficit*=np.clip((target[:,2]-118.)/6.,0.,1.)
        smooth=gaussian_filter(deficit.reshape(75,53),(1.36,4.2)).ravel()
        lift=np.maximum(smooth*1.31,deficit)
        target[:,[0,2]]+=((target-base)[:,[0,2]]*(lift/initial)[:,None])
        assert np.min(initial[target[:,2]>126]+lift[target[:,2]>126]-surface[target[:,2]>126])>.67
        def stole(u,v):
            k=round(u*52)+round(v*74)*53
            return (*target[k],*cloth[k][3:])
        panel('Body',52,74,stole,side<0)
        for edge in (0.,1.):
            def binding(u,v):
                x,y,z,_,_,col=stole(edge,u)
                return (x-1.22*v*tanh((.5-u)*16),y+.44*side*(1-2*edge)*v,z-v*.73,u*4.56,v*.04,dye(col,.71))
            panel('Body',74,2,binding)
    else:
        def apron(u,v):
            a=(u-.5)*(1.59+.39*v)
            fold=sin(21*u+v*5)+.24*cos(43*u+v*2)
            z=97-v*52+1.2*sin(12*u+v)+.35*fold
            return (m.spine(i,z)[0]+(16.+5*v+fold)*cos(a),(22+5*v+fold)*sin(a),z,u*1.17,v*1.58,
                  dye(wrap,.97+.12*fold-.16*v))
        panel('Body',44,24,apron,True)
    if i<2:
        yarn=(.436,.307,.181) if i==0 else (.109,.122,.115)
        edge=(.285,.131,.064) if i==0 else (.248,.219,.169)
        def pleat(a):
            return .57*sin(9*a+1.2*sin(3*a+i))+.27*sin(17*a+i)+.14*cos(26*a+.22)
        def crown(u,v):
            a=(u-.5)*tau
            t=pi*.4996*v
            fold=pleat(a+.15*sin(v*4+i))*(1.-.42*v)
            r=cos(t)
            x=1.74+(11.25+.49*fold)*r*cos(a)-.72*v
            y=(9.43+.68*fold)*r*sin(a)+.48*v*(-1)**i
            z=17.+(13.07+.49*sin(3*a+i)*r)*sin(t)+.53*fold*r
            z+=4.46*max(0.,cos(a))*r*r
            z+=.23*sin(5*y*.39+.37*x+i)*sin(t)**4
            return (*m.shape(i,(x,y,z)),u*2.23,v*.67,dye(yarn,.9+.14*fold))
        panel('Veil',108,23,crown)
        # A single continuous length of linen pinned at each temple. Its
        # turned edges overlap diagonally and drop behind the ears.
        def wrapface(u,v):
            a=(u-.5)*tau
            s=sin(a)
            bias=(-1)**i
            under=16.84+1.04*cos(a*2)+.73*bias*s+.29*sin(6*a+2*i)+.12*cos(13*a+i)
            under+=3.65*max(0.,cos(a))
            span=6.2+.64*cos(3*a+i)+.72*s*bias
            z=under+v*span
            line=.24+.164*s*bias+.044*cos(3*a+.51)
            line2=.65-.14*bias*s+.042*sin(4*a+1.79)
            turn=.31*gauss((v-.061)/.064)+.29*gauss((v-line-.08)/.07)
            turn+=.31*gauss((v-line2-.079)/.086)+.13*sin(26*v+3.*s)
            turn-=.30*gauss((v-line)/.037)+.30*gauss((v-line2)/.052)
            turn+=.17*cos(11*a+2*v)+.12*sin(6*a+8*v)+.22*pleat(a)
            rr=(11.88+turn+.29*sin(v*pi)-max(z-20.,0.)**2*.047)
            rr-=1.09*gauss(v/.036)+1.12*gauss((1-v)/.074)
            shade=.91+.107*turn-.24*gauss((v-line)/.06)-.17*gauss((v-line2)/.07)
            tone=mix(yarn,edge,.38) if v<.085 or line2<v<line2+.05 else yarn
            return (*m.shape(i,(1.94+rr*cos(a),(rr-1.88)*sin(a),z)),
                    2.34*u,v*.22,dye(tone,shade))
        panel('Veil',152,34,wrapface)
        # Running stitches through the turned underside of the brow.
        for j in range(78):
            def thread(u,v):
                s=.232+.00684*(j+.7*u)
                a=tau*(s-.5)
                x,y,z,_,_,_=wrapface(s,.059+.009*sin(j*2.)+.008*(v-.5))
                b=.052+.082*sin(pi*u)
                return (x+b*cos(a),y+b*sin(a),z+(v-.5)*.086,u*.02,v*.006,dye(edge,1.+.17*cos(j)))
            panel('Veil',3,1,thread)
        def drape(u,v):
            s=2*u-1
            a=pi+s*(2.21+.116*sin(5*v+u)-.051*cos(8*v+i))
            fade=min(1.,v*9.)
            ripple=pleat(a+.149*sin(5*v+i))
            tuck=.62*sin(43*u+1.82*sin(6*v+i))+.48*cos(71*u+7*v)
            r=11.45+v*2.75+6.3*v**2+.41*ripple+.14*sin(27*v+5*a)
            r+=fade*(.68+tuck+.57*sin(7*u-9*v))-.92*gauss(v/.055)
            x=1.8+r*cos(a)+3.2*v*v*s*s
            y=(r-1.86)*sin(a)
            z=23.1-v*(46+6*i)+1.25*s+.49*sin(6*a+i)+1.7*v*sin(16*u+i)
            z-=2.3*v*s*(-1)**i
            rim=round(min(u,1.-u)*96)
            tone=mix(yarn,edge,.69) if rim in (1,4) else yarn
            shade=.96+.13*ripple+.11*tuck-.29*gauss((rim-2)/1.5)
            return (*m.shape(i,(x,y,z)),u*2.2,v*1.5,dye(tone,shade))
        panel('Veil',96,48,drape,True)
        for k in (0,1):
            def turnback(u,v):
                x,y,z,s,t,col=drape(k,u)
                return (x-.91*v,y+(k-.5)*.76*v,z-.3*v,s+.028*v,t,dye(col,.67))
            panel('Veil',48,2,turnback)
    for k,(p,t,col,faces) in out.items():
        p,t,col,f=map(np.asarray,(p,t,col,faces))
        assert p.shape==col.shape==(len(t),3)
        assert np.isfinite(p).all() and np.isfinite(t).all() and col.min()>=0 and col.max()<=1
        assert f.min()>=0 and f.max()<len(p)
        v0,v1,v2=p[f].transpose(1,0,2)
        idx=np.linalg.norm(np.cross(v0-v1,v2-v0),axis=1)>.00002
        assert idx.mean()>.975
        out[k]=(p.tolist(),t.tolist(),col.tolist(),f[idx].tolist())
    return out

def bake():
    with (BANK.parent/'market_people.bin').open('rb') as f:original=pickle.load(f)
    pack={}
    for i in range(5):
        for key,mesh in outfit(i,original).items():
            tag='MarketNPC%d_%s_Cloth'%(i,'Head' if key=='Veil' else key)
            assert 'Cloth' in original[tag[:-6]]
            pack[tag]=(i,key,mesh)
    assert len(pack)==22
    tmp=BANK.with_suffix('.new')
    with tmp.open('wb') as f:pickle.dump(pack,f,protocol=4)
    tmp.replace(BANK)
    print(len(pack),'garments',sum(len(m[2][3]) for m in pack.values()),'triangles')

def install():
    import unreal as u
    import galilee_build as b,galilee_materials as m,loom_yarn as yarn
    old=m.folder,m.src
    try:
        m.folder=DEST
        m.surface('Spun',None,yarn.shader)
        mat=u.load_asset(DEST+'/Surfaces/M_Spun')
        assert mat
        with BANK.open('rb') as f:pack=pickle.load(f)
        scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
        for label,(i,key,data) in pack.items():
            actor=scene[label]
            assert u.Name(label[:-6]) in actor.get_editor_property('tags')
            digest=hashlib.sha256(pickle.dumps(data,protocol=4)).hexdigest()[:12]
            path=DEST+'/Meshes/SM_Loom_%d_%s%s'%(i,key,digest)
            mesh=b.mesh(label,data,path)
            mesh.set_material(0,mat)
            assert b.lib.save_loaded_asset(mesh,False)
            actor.modify()
            c=actor.static_mesh_component
            c.modify();c.set_static_mesh(mesh);c.set_material(0,mat)
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            c.set_editor_property('bounds_scale',1.36)
            assert c.get_material(0)==mat
        u.log('CHECK Loom installed %d garments, %d triangles'%(len(pack),sum(len(m[2][3]) for m in pack.values())))
    finally:m.folder,m.src=old

if __name__=='__main__':bake()
