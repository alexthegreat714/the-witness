"""Procedural market grooms. Bake with CPU Python and run install() in an open Kinneret."""
from pathlib import Path
import pickle, hashlib
tools=Path(__file__).resolve().parent
bank=tools/'baked/groom.bin'
root='/Game/FirstCatch/Banks/Performance/Groom'

def bake():
    import numpy as np
    from scipy.interpolate import LinearNDInterpolator
    import market_people as m, villagers as v
    from numpy import sin,cos,pi
    data=pickle.loads((tools/'baked/dialogue_faces.bin').read_bytes())
    record={}
    def vector(*xyz):return np.stack(np.broadcast_arrays(*xyz),-1)
    def unit(x):return x/np.maximum(1e-8,np.linalg.norm(x,axis=-1,keepdims=True))
    for i,role in enumerate(m.STYLES):
        size=m.SIZES[i]
        base=np.array(m.spine(i,141))
        rng=np.random.default_rng(4318+i)
        rnd=rng.uniform
        skin,faceanim=data[f'Market{i}_'+v.SKINS[role]]
        xyz=np.array(skin[0])/size-base
        hair=np.array([(.024,.012,.008),(.072,.057,.044),(.035,.019,.011),(.017,.012,.009),(.029,.015,.008)][i])
        def pigment(n,grey=0.,filament=False):
            colors=hair*rng.lognormal(0.,.32,(n,1))
            silver=rng.random(n)<grey
            # Reserve silver for narrow wisps. A broad grey ribbon at the crown
            # otherwise catches the sky like a piece of metal.
            silver_tone=[.155,.139,.121] if filament else [.071,.053,.041]
            colors[silver]=np.array(silver_tone)*rnd(.52,1.05,(sum(silver),1))
            return np.clip(colors,0,1)
        # Sweep curved strips along guides. UV2..5 transport each strand with
        # its own follicle, even when part of the beard hangs below the chin.
        chunks=[]
        def strip(p,normal,radius,color,morph=None,drag=.1,wide=False,surface=False,root=.72):
            n,k,_=p.shape
            t=np.linspace(0,1,k)[None,:,None]
            norm=unit(np.broadcast_to(normal,p.shape))
            axis=unit(np.gradient(p,axis=1))
            side=unit(np.cross(axis,norm))
            rad=np.asarray(radius).reshape(-1,1,1)
            if not surface:rad=rad*(1-.965*t**2.3)*(.72+.28*sin(pi*t))*(1.-(1.-root)*np.exp(-t*10.))
            roll=rnd(-.23,.23,(n,1,1))*sin(t*pi)
            side=unit(side+roll*norm)
            mcols=3 if wide else 2
            u=np.linspace(-1,1,mcols)[None,None,:,None]
            pos=p[:,:,None,:]+rad[:,:,None,:]*(u*side[:,:,None,:]+(1-u*u)*.37*norm[:,:,None,:])
            uv=vector((u[...,0]+1)/2,np.broadcast_to(t,(n,k,mcols)))
            rgb=np.broadcast_to(color[:,None,None,:],pos.shape)*(.64+.41*np.minimum(1,t*3)[:,:,None,:])
            if wide:rgb[:,:,[0,-1],:]*=.72
            initial=np.zeros((n,10)) if morph is None else morph
            delta=np.zeros(pos.shape[:-1]+(10,))
            delta[:,:,:,:]=initial[:,None,None,:]
            delta[:,:,:,8]=np.reshape(drag,(-1,1,1))*t**1.9
            delta[:,:,:,9]=rnd(0,6.28,(n,1,1))
            idx=np.arange(n*k*mcols).reshape(n,k,mcols)[:,:-1,:-1].ravel()
            # UE faces are clockwise seen from outside.
            faces=np.concatenate((vector(idx,idx+1,idx+mcols),vector(idx+1,idx+mcols+1,idx+mcols)))
            chunks.append((pos.reshape(-1,3),uv.reshape(-1,2),np.clip(rgb.reshape(-1,3),0,1),faces,delta.reshape(-1,10)))
        def finish(part):
            tris=[]; first=0
            for p,uv,c,f,d in chunks:
                tris.append(first+f);first+=len(p)
            p,uv,c,d=[np.concatenate([x[k] for x in chunks]) for k in (0,1,2,4)]
            p=(p+base)*size
            assert np.isfinite(np.column_stack((p,uv,c,d))).all()
            f=np.concatenate(tris)
            a,b,e=p[f].transpose(1,0,2)
            areas=np.linalg.norm(np.cross(b-a,e-a),axis=1)
            f=f[areas>1e-6]
            assert len(f)>.985*len(areas) and f.max()<len(p) and p[:,2].max()<186
            assert c.min()>=0 and c.max()<=1
            anim=d.reshape(len(p),5,2).transpose(1,0,2)
            record[f'MarketNPC{i}_Head_'+part]=((p.tolist(),uv.tolist(),c.tolist(),f.tolist()),anim.tolist())
            print(i,part,len(f),'triangles',p.min(0).round(1),p.max(0).round(1),flush=True)
            chunks.clear()
        # Project roots to real triangles rather than flat rows of hairs.
        def sample(geom,anim,n,mask,exact=False):
            p=np.asarray(geom[0])/size-base
            f=np.asarray(geom[3])
            tri=p[f]
            a,b,c=tri.transpose(1,0,2)
            area=np.linalg.norm(np.cross(b-a,c-a),axis=1)
            if exact:
                # Test the follicle itself against the growth boundary. The
                # edges of the artist's face triangles must never read as a
                # sawtooth pattern in the beard or as bald stripes in the lip.
                cheek=((tri[:,:,2].min(1)<14.6)&(tri[:,:,2].max(1)>2.)&(tri[:,:,0].max(1)>3.))
                area*=cheek
                ids=rng.choice(len(f),size=130*n,p=area/area.sum())
                w=rng.dirichlet(np.ones(3),len(ids))
                q=(tri[ids]*w[:,:,None]).sum(axis=1)
                prob=np.asarray(mask(*q.T),float)
                keep=np.flatnonzero(rng.random(len(ids))<prob)[:n]
                assert len(keep)==n,(i,n,len(keep))
                ids,w=ids[keep],w[keep]
            else:
                area*=mask(*tri.mean(axis=1).T)
                ids=rng.choice(len(f),size=n,p=area/area.sum())
                w=rng.dirichlet(np.ones(3),n)
            pts=(tri[ids]*w[:,:,None]).sum(axis=1)
            basis=np.asarray(anim).transpose(1,0,2).reshape(len(p),-1)
            offsets=(basis[f[ids]]*w[:,:,None]).sum(axis=1)
            d=np.zeros((n,10));d[:,:8]=offsets[:,6:14]
            return pts,d
        brow,anim=data[f'Market{i}_Brow']
        n=720 if i>=2 else 580
        bp,d=sample(brow,anim,n,lambda x,y,z:1)
        # Arc the brow from short upright medial hairs to swept tails.
        x,y,z=bp.T;sg=np.sign(y);r=np.clip((abs(y)-1.4)/4.8,0,1)
        N=unit(vector(1,sg*(.12+r*.97),-.05))
        dirn=unit(vector(-.08-r*.97,sg*(.44+.98*r),.89-1.82*r+rnd(-.23,.23,n)))
        t=np.linspace(0,1,4)[None,:,None]
        guides=bp[:,None,:]+dirn[:,None,:]*rnd(.28,.75,(n,1,1))*t+N[:,None,:]*(.052+.084*sin(t*pi))
        guides[:,:,2]-=.097*t[:,:,0]**2
        density=np.clip(1.-.36*r**2-.29*np.exp(-13*r),.43,1.)
        strip(guides,N[:,None,:],rnd(.018,.048,n)*density,pigment(n,.09 if i==1 else .003,True),d,0.,root=.54)
        finish('Brow')
        if i<2:
            # A narrow bank of fine growth follows each temple just under
            # the headscarf. The hair is swept back from the brow and turns
            # against the ears, with a few untucked strands at the hairline.
            for s in [-1,1]:
                n=260
                a=rnd(.34,1.17,(n,1))
                t=np.linspace(0.,1.,8)[None,:]
                ph=rnd(-pi,pi,(n,1))
                rnd0=rng.normal(0,.19,(n,1))
                az=a+(.29+.20*cos(a))*t+.022*sin(5*t+ph)
                h=21.49-3.06*a+1.46*t-.47*t*t+rnd0+.56*s*(-1)**i
                h+=.17*sin(ph+7*t)+.29*cos(4*az)
                bulge=.13+.23*sin(t*pi)-.21*t
                y=(7.88 if i==0 else 7.18)+bulge
                p=vector(1.49+(10.37+bulge)*cos(az),s*y*sin(az),h)
                strip(p,vector(cos(az),s*sin(az),.13),rnd(.021,.086,n),
                      pigment(n,.24 if i==1 else .012,True),drag=.09,root=.32)
                # Swept baby hairs with tips descending into the ear cavity.
                n=74
                q=rnd(.77,1.25,(n,1));ph=rnd(-pi,pi,(n,1))
                az=q+.47*t+.072*sin(6*t+ph)
                p=vector(1.92+10.23*cos(az),s*((7.64 if i==0 else 7.14)*sin(az)+.34*t),
                         21.3-2.14*q-rnd(2.3,6.9,(n,1))*t+.38*sin(8*t+ph))
                strip(p,vector(cos(az),s*sin(az),.05),rnd(.016,.036,n),
                      pigment(n,.34 if i==1 else .015,True),drag=.29,root=.31)
        if i>=2:
            # Form the scalp in angular coordinates directly from each skull.
            center=np.array([1.35,0,17.55])
            radii=np.array([10.7,7.95 if i<4 else 7.45,10.05])
            points=(xyz-center)/radii
            dz=xyz[:,2];x,y,z=points.T
            use=(dz>13)&(np.abs(y)<1.09)&(np.linalg.norm(points,axis=1)>.73)
            az=np.arctan2(y,x)[use]
            alt=np.arctan2(z,np.hypot(x,y))[use]
            scale=np.linalg.norm(points[use],axis=1)
            fit=LinearNDInterpolator(np.column_stack((np.r_[az-2*pi,az,az+2*pi],np.tile(alt,3))),np.tile(scale,3),fill_value=.99)
            def profile(a):
                edge=np.interp(np.arccos(np.cos(a)),[0,.45,.82,1.09,1.30,1.83,2.43,pi],
                              [22.13,22.46,21.6,19.2,17.8,17.9,13.7,12.6])
                delta=(.047 if i==2 else .079 if i==3 else -.062)*np.maximum(0,cos(a))
                return np.arcsin((edge-center[2])/10.05)+.032*sin(7*a+i)+.012*cos(17*a)+delta
            def surface(a,h,depth):
                xyz=vector(cos(h)*cos(a),cos(h)*sin(a),sin(h))
                nearby=np.clip(fit(np.arctan2(sin(a),cos(a)),h),.90,1.09)
                normal=unit(xyz/radii)
                return center+xyz*radii*nearby[...,None]+normal*depth[...,None],normal
            # Dense undercoat fitted around the temple and the nape.
            a=np.arange(128)[:,None]*pi/64
            t=np.linspace(0,1,18)[None,:]
            # Withdraw the opaque backing from the front. Individual growth
            # starts at the skin and covers this seam at varying distances.
            rim=np.maximum(0.,cos(a))**.6
            el=(profile(a)+.143*rim)*(1-t)+1.566*t
            p,N=surface(a,el,.21+.37*sin(t*pi)+.064*sin(31*a+7*t))
            strip(p,N,.36*np.maximum(.018,cos(el)).mean(axis=1)+.085,pigment(len(a))*.53,drag=0,surface=True)
            # Circular flow around the occipital whorl, with independent banks
            # of smaller side curls and sparse flyaways following the same guides.
            for n,layer in [(312,0),(425,1),(643,2)]:
                k=(10,8,7)[layer]
                t=np.linspace(0.,1.,k)[None,:]
                angle=rnd(-pi,pi,(n,1))
                front=np.maximum(0,cos(angle))
                direction=(1 if i!=3 else -1)
                # The clerk's fringe separates at a loose off-centre part.
                # The salter has windblown curls, the cook a shorter crop.
                branch=np.tanh(6.8*(angle+(.30 if i==4 else -.43)))
                sweep=(.38+.12*front if i==2 else .24+.11*front if i==3 else .42+.17*front)
                drift=sweep*rnd(.72,1.12,(n,1))*(direction if i==3 else branch)
                phase=rnd(0,2*pi,(n,1))
                frizz=(.059,.044,.041)[layer]*(1.69 if i==3 else 1)
                wave=sin(7*t+phase)+.33*sin(13.3*t+phase*1.35)
                a=angle+drift*(t-.59)+frizz*wave
                crown=rnd(1.18,1.57,(n,1)) if layer==0 else rnd(.52,1.49,(n,1))
                h0=profile(angle)
                # Avoid a bowl cut. Some locks turn back, others spring out.
                low=h0+rnd(-.04,.29,(n,1))
                if layer==0:low+=.26
                low-=.21*(1-front)*np.clip((abs(angle)-1.65)*2,0,1)
                low=np.clip(low,h0-.2,crown-.11)
                h=crown*(1-t)+low*t
                volume=(1.15 if i==4 else 1.4 if i==2 else .93)
                lift=.07+rnd(.75,1.41,(n,1))*volume*(sin(pi*t*.95)**.74)+.19*wave
                lift+=(.05,.25,.44)[layer]*(1.-(1-t)**3)+.20*front
                p,N=surface(a,h,lift)
                p[:,:,2]-=(3.75+1.32*cos(phase))*np.clip((np.abs(angle)-1.56)*1.95,0,1)*t**3
                p[:,:,2]-=front*t**4*(.43+.39*sin(4*angle+i))
                width=(.39,.128,.034)[layer]*rnd(.63,1.37,n)
                strip(p,N,width,pigment(n,.05 if i==2 else .001,layer==2),
                      drag=(.14,.26,.44)[layer],wide=layer<2,root=.32)
            # Sibling fibres cluster in slender bundles and split near the
            # tips, with isolated hairs escaping along the silhouette.
            parent=131
            n=parent*5
            t=np.linspace(0.,1.,10)[None,:]
            def clump(lo,hi):
                return rnd(lo,hi,(parent,1)).repeat(5,axis=0)
            a0=clump(-pi,pi)+rng.normal(0,.013,(n,1))
            phase=clump(0,2*pi)
            lead=np.tanh(5*(a0+(.30 if i==4 else -.43))) if i!=3 else -1.
            a=a0+lead*clump(.24,.56)*t+.086*sin(8*t+phase)+.014*sin(15*t+phase)
            a+=rng.normal(0,.026,(n,1))*t*t
            start=clump(.96,1.47)
            end=profile(a0)+clump(-.08,.49)+rng.normal(0,.039,(n,1))
            h=start*(1-t)+end*t
            lift=.02+clump(1.36,2.27)*volume*sin(pi*t*.86)**.88+.23*sin(7*t+phase)
            lift+=t*rng.normal(.04,.093,(n,1))
            p,N=surface(a,h,lift)
            strip(p,N,rnd(.014,.034,n),pigment(n,.081 if i==2 else .004,True)*1.20,drag=.40,root=.50)
            # Short growth along the hairline has its own direction and density.
            # No shared straight card edge sits on the forehead.
            n=775
            t=np.linspace(0,1,5)[None,:]
            a0=rnd(-1.37,1.37,(n,1))
            phase=rnd(-pi,pi,(n,1))
            h0=profile(a0)+rng.normal(.025,.058,(n,1))
            flow=np.tanh(6*(a0+(.30 if i==4 else -.43))) if i!=3 else -1.
            a=a0+t*rnd(.074,.31,(n,1))*flow+.025*sin(5*t+phase)*t
            h=h0+t*rnd(.17,.43,(n,1))
            p,N=surface(a,h,-.028+t*rnd(.24,.73,(n,1))+.16*sin(t*pi))
            strip(p,N,rnd(.016,.069,n),pigment(n,.034 if i==2 else .002,True)*.97,drag=.11,root=.27)
        # Loose temple locks under cloth or descending into the sideburns.
        for sign in (-1,1):
            n=91 if i<2 else 130
            t=np.linspace(0,1,8)[None,:]
            x=rnd(2.5,7.3,(n,1))
            ph=rnd(0,6.28,(n,1))
            reach=rnd(4.9,10.5 if i<2 else 9.,(n,1))
            if i in (2,3):
                # Descend in front of the ear, folding inward at the cheekbone.
                reach+=np.clip(x-3.6,0,1)*2.35
            a=x-(.62 if i in (2,3) else 1.85)*t+.48*sin(t*6+ph)+.24*sin(12*t+ph)
            b=sign*((8.22 if i==0 else 7.68 if i==1 else 8.10)+.41*sin(t*7+ph)
                    -(.98 if i in (2,3) else .59)*t+rnd(-.36,.72,(n,1)))
            c=19.65-reach*t+.58*cos(ph)
            p=vector(a,b,c)
            strip(p,vector(.38,sign,.1),rnd(.024,.132,n),pigment(n,.29 if i==1 else .02),drag=.36,root=.43)
        if i in (2,3,4):
            # Lower cheek follicles carry the jaw and corner deltas of the
            # exact skin triangle. Separate philtrum guides clear talking lips.
            for lip in ((False,True) if i<4 else (False,)):
                n=(780 if lip else 3050) if i!=4 else 1320
                def mask(x,y,z):
                    a=abs(y)
                    if lip:
                        upper=10.13-.058*a+.067*cos(2.27*y)
                        lower=9.20-.047*a+.074*cos(y*2.3)
                        edge=np.clip((3.22-a)/.38,0,1)*np.clip(a/.60,.07,1.)
                        return ((x>10.95)&(z>=lower)&(z<=upper))*edge
                    edge=6.54+.33*np.exp(-y*y)+np.clip(a-2.25,0.,4.)*.98
                    edge+=.16*sin(2.28*y+i)+.15*cos(2.41*y)
                    border=np.clip((edge+.63-z)/1.13,0,1)
                    jaw=(x>9.32-.89*a)&(x>3.52)&(z>3.10)
                    side=(x>3.9)&(x<7.24)&(a>5.65)&(z>8.1)&(z<13.9)
                    sidefade=np.clip((7.26-x)/1.3,0,1)*np.clip((14.4-z)/.9,0,1)
                    return np.maximum(jaw*border,side*sidefade if i<4 else 0.)
                points,morph=sample(skin,faceanim,n,mask,exact=True)
                x,y,z=points.T;sg=np.sign(y)
                normal=unit(vector(1,sg*abs(y)**1.6*.095,-np.clip((5-z)*.34,0,.6)))
                t=np.linspace(0,1,5)[None,:]
                length=rnd(.68,1.28,(n,1))*(1.18 if lip else {2:2.71,3:1.79,4:.196}[i])
                radius=rnd(.024,.093,n) if i<4 else rnd(.014,.025,n)
                if lip:
                    length*=np.clip((abs(y)/2.65)**.94,.35,1.54)[:,None]
                    radius*=.79
                elif i<4:
                    # Longest beneath the chin, then feather to short cheek hairs.
                    length*=np.clip(1.23-.044*abs(y)-.055*(z-5),.52,1.24)[:,None]
                ph=rnd(0,6.28,(n,1))
                p=points[:,None,:]+normal[:,None,:]*((.009+(.44 if i<4 else .071)*sin(t*2.35))[:,:,None])
                p[:,:,1]+=sg[:,None]*(t*(.82 if lip else -.43)+.12*sin(7*t+ph)*t)*np.minimum(1,length)
                if not lip and i<4:
                    # Several tufts keep similar direction along the chin,
                    # with a slight wave and a little separation at the tip.
                    curl=.24*sin(6*t+2.38*y[:,None]+.23*ph)
                    p[:,:,0]+=curl*t+.51*t*np.clip((abs(y)-3.)*.5,0,1)[:,None]
                    p[:,:,1]+=.13*sin(t*8+ph*.65)*t
                p[:,:,2]-=length*t
                strip(p,normal[:,None,:],radius,pigment(n,.084 if i==2 else .002),morph,
                      .038 if lip else (.106 if i<4 else .003),root=.33)
                # Fine rim and broken silver ends catch grazing light. Preserve
                # submillimetre attachment even for the longest filaments.
                if i<4:
                    use=np.arange(0,n,4)
                    tips=p[use].copy()
                    tips[:,:,1]+=.14*t*sin(5*t+ph[use])
                    tips[:,:,0]+=.14*t
                    tips[:,:,2]-=(.09 if lip else .37)*t
                    strip(tips,normal[use,None,:],rnd(.012,.027,len(use)),
                          pigment(len(use),.22 if i==2 else .004,True),morph[use],
                          .045 if lip else .124,root=.38)
        finish('Skin')
    assert len(record)==10
    pending=bank.with_suffix('.building')
    pending.write_bytes(pickle.dumps(record,protocol=4))
    pending.replace(bank)

colour=r"""
    // Comb lines follow each guide. Fade to mean colour below subpixel detail.
    float tip=saturate(UV.y);
    float strand=UV.x+sin(tip*3.5+Context.y)*.021+sin(tip*9.+Context.y)*.017;
    float x=strand*48.+Context.y;
    float fine=saturate(1.-abs(ddx(x))*.22-abs(ddy(x))*.22);
    float wave=.16*sin(x)+.13*sin(1.95*x+1.1)+.07*sin(2.57*x+.3);
    float edge=saturate(4.*strand*(1.-strand));
    float core=smoothstep(.09,.76,tip)*(1.-smoothstep(.83,1.,tip));
    float3 albedo=Tint.rgb*(.72+.31*edge+fine*wave+.09*core);
    return albedo*lerp(float3(.51,.47,.46),float3(1.11,1.,.96),smoothstep(0.,.67,tip));
"""
motion=r"""
    float bias=clamp(Bind.y*.46,-1.,1.);
    float3 localDelta=float3(First.xy,Second.x)*Jaw;
    localDelta+=float3(Second.y,Third.xy)*(Corner+LipSide*bias-.56*Roundness);
    localDelta.x+=.57*Roundness*Fourth.y;
    localDelta.z+=Fourth.x*(BrowLift+BrowSide*bias);
    float breeze=Seconds*2.27+.54*sin(Seconds*1.1);
    float ripple=sin(Seconds*4.3+Context.y)*.044;
    localDelta.xy+=Context.x*float2(.65*PitchLag+.155*sin(breeze)+ripple,
                                      .8*YawLag+.22*sin(breeze*1.33+.4)+ripple);
    return localDelta;
"""
def check():
    import tempfile,subprocess
    compilers=sorted(Path('C:/Program Files (x86)/Windows Kits/10/bin').glob('*/x64/dxc.exe'))
    if compilers:
        with tempfile.TemporaryDirectory() as tmp:
            source=Path(tmp)/'hair.hlsl'
            source.write_text('float3 pigment(float3 Tint,float2 UV,float2 Context){'+colour+'}'+
                'float3 wind(float2 First,float2 Second,float2 Third,float2 Fourth,float2 Context,'
                'float Jaw,float Corner,float Roundness,float BrowLift,float YawLag,float PitchLag,float Seconds,float3 Bind,float BrowSide,float LipSide){'+motion+'}')
            subprocess.run([str(compilers[-1]),'-T','lib_6_3','-Fo',str(source.with_suffix('.bin')),str(source)],check=True)
            print('Hair pigment and movement HLSL checked')

def shader(name,mat,node,link,prop,sample,vertex):
    import unreal as u
    def custom(label,code,x,y,args):
        inputs=[]
        for key in args:
            p=u.CustomInput()
            p.set_editor_property('input_name',key)
            inputs.append(p)
        op=node('Custom',x,y,inputs=inputs,code=code,
                output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,description=label)
        for k,v in args.items():link(v,op,k)
        return op
    def uv(i):return node('TextureCoordinate',-1350,-430+134*i,coordinate_index=i)
    args={k:uv(j+2) for j,k in enumerate(('First','Second','Third','Fourth','Context'))}
    args['Bind']=node('LocalPosition',-1450,2180,included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    args['Seconds']=node('Time',-1410,589)
    for j,(idx,key) in enumerate(((0,'Jaw'),(1,'Roundness'),(2,'Corner'),(3,'BrowLift'),(11,'BrowSide'),(13,'LipSide'),(20,'YawLag'),(21,'PitchLag'))):
        args[key]=node('ScalarParameter',-1270,800+146*j,parameter_name=key,
                       use_custom_primitive_data=True,primitive_data_index=idx,default_value=0.)
    delta=custom('Follicle and loose tip motion',motion,-590,683,args)
    world=node('Transform',-245,756,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
               transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(delta,world,'')
    prop(world,'WORLD_POSITION_OFFSET')
    color=custom('Comb and shaded roots',colour,-462,-313,dict(Tint=vertex,UV=uv(0),Context=args['Context']))
    prop(color,'BASE_COLOR')
    import cast_surfaces
    cast_surfaces.hair(node,link,prop,custom('Market strand finish',
        cast_surfaces.groom_finish,-526,40,dict(UV=uv(0),Context=args['Context'])))

def install():
    import unreal as u
    import galilee_build as b,galilee_materials as m
    old=m.folder
    try:
        m.folder=root
        m.surface('Fibre',None,shader)
        mat=u.load_asset(root+'/Surfaces/M_Fibre')
        assert mat
        actors={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
        table=pickle.loads(bank.read_bytes())
        assert len(table)==10 and all(label in actors for label in table)
        total=0
        for label,(data,anim) in table.items():
            digest=hashlib.sha256(pickle.dumps((data,anim),4)).hexdigest()[:12]
            mesh=b.mesh(label,data,root+'/Meshes/SM_Groom_'+label+'_'+digest,anim)
            mesh.set_material(0,mat)
            assert b.lib.save_loaded_asset(mesh,False)
            actor=actors[label]
            actor.modify()
            component=actor.static_mesh_component
            component.modify()
            component.set_static_mesh(mesh)
            component.set_material(0,mat)
            assert component.get_material(0)==mat
            total+=len(data[3])
        u.log('CHECK hair 10 sections %d triangles'%total)
    finally:m.folder=old

if __name__=='__main__':
    check()
    bake()
