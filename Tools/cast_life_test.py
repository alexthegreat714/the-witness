"""Offline bank/pose and custom HLSL checks. No engine launch, map updates or GPU."""
import ast
import pickle
import re
from pathlib import Path
import subprocess
import tempfile
import numpy as np
import cast_life as life

def verify_hands():
    with life.bank.open('rb') as f:
        hands=pickle.load(f)
    assert len(hands)==10
    for label,(skin,data,anim) in hands.items():
        vertices,uv,colors,faces=map(np.asarray,data)
        counts=len(vertices)
        channels=np.asarray(anim).transpose(1,0,2).reshape(counts,14)
        poses=channels[:,:9].reshape(counts,3,3)
        assert np.isfinite(poses).all() and np.count_nonzero(channels[:,9:])==0
        seam=vertices[:,0]<12.
        assert (np.abs(poses[seam])<.0001).all()
        for weights in ([1,0,0],[0,1,0],[0,0,1],[.33,.21,.46],[0,.3,.4]):
            shift=np.einsum('ijk,j->ik',poses,weights)
            dist=np.linalg.norm(shift,axis=1)
            assert (dist>.1).sum()>200 and .1<dist.max()<12.
            points=vertices+shift
            a,b,c=points[faces].transpose(1,0,2)
            assert np.linalg.norm(np.cross(a-b,c-b),axis=1).min()>1.e-8
    print('Verified 50 hand poses including wrist seams, blend limits and triangle areas')

def shader_checks():
    kit=Path('C:/Program Files (x86)/Windows Kits/10/bin')
    compilers=sorted(kit.glob('*/x64/dxc.exe'))
    if not compilers:
        print('Skipping HLSL check, install a Windows SDK with dxc to enable')
        return
    import resident_joint as joint
    def expression(name):
        if name in joint.CONTROL_NAMES:return 'float'
        if name=='WeightMap':return 'float2'
        if name in ('LArmX','LArmY','LRadiusYaw','LRadiusZ','RArmX','RArmY','RRadiusYaw','RRadiusZ','DrapeL','DrapeR'):return 'float'
        if name in ('Role','LidTone','BrowSide','LipSide','Smile','Tension','Squint','Lid','Press','Arc'): return 'float'
        if name in ('Coord','Coordinates','Mask','Eye') or re.fullmatch('U[0-9]',name): return 'float2'
        if name in ('Portrait','Clerk','Spread','Hold','Point','Seconds','Jaw','Corner','Market','BrowLift','Heading','Roundness','Blink','EyeYaw','EyePitch','AxisX','AxisY','Swing','LeftLift','RightLift','FootX','FootY'): return 'float'
        return 'float3'
    functions=[]
    for file in ('people_finish','cast_life','footfall_materials','face_install'):
        source=(life.tools/(file+'.py')).read_text(encoding='utf8')
        for n in ast.walk(ast.parse(source)):
            if not isinstance(n,ast.Call) or getattr(n.func,'id',None)!='custom': continue
            if not isinstance(n.args[1],ast.Constant): continue
            signature=', '.join(expression(k.arg)+' '+k.arg for k in n.keywords if k.arg)
            if file=='cast_life':
                signature=', '.join(expression(k)+' '+k for k in ('U0','U1','U2','U3','U4','Spread','Hold','Point'))
            typ='float' if len(n.args)>4 else 'float3'
            functions.append(f'{typ} test{len(functions)}({signature}) {{ {n.args[1].value} }}')
        # Compile the dynamically assembled displacement code with exactly
        # the input names sent to Unreal. Substitute a minimal expression factory.
        if file in ('footfall_materials','face_install'):
            fn=next(f for f in ast.parse(source).body if isinstance(f,ast.FunctionDef))
            class Enum:
                def __getattr__(self,key):return self
            scope={'u':Enum(),'look':type('Look',(),{'skin':{'Young'}})}
            exec(compile(ast.Module(body=[fn],type_ignores=[]),file,'exec'),scope)
            def captured(label,code,x,y,**kwargs):
                args=', '.join(expression(k)+' '+k for k in kwargs)
                functions.append(f'float3 test{len(functions)}({args}) {{ {code} }}')
            noop=lambda *args,**kwargs:None
            for name in ('Young','Iris','Cloth','Skin'):
                scope[fn.name](name,noop,noop,noop,None,captured,noop)
    for name in ('Young','Iris','Cloth','Skin','Brow'):
        joint.resident(name,{'Young'},noop,noop,noop,None,captured,noop,Enum())
    with tempfile.TemporaryDirectory() as folder:
        p=Path(folder)/'pass.hlsl'
        p.write_text('\n'.join(functions))
        subprocess.run([str(compilers[-1]),'-T','lib_6_3','-Fo',str(p.with_suffix('.bin')),str(p)],check=True)
    print('DXC checked',len(functions),'static HLSL blocks')

if __name__=='__main__':
    verify_hands()
    shader_checks()
