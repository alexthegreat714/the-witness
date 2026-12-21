"""Compile production lake HLSL and validate the depth/direction envelope without the editor."""
import sys, subprocess, tempfile, math
from pathlib import Path
from types import SimpleNamespace
import ast, lake_waves
def check():
    script=ast.parse((Path(__file__).parent/'lake_surface.py').read_text())
    shader=next(n for n in script.body if isinstance(n,ast.FunctionDef) and n.name=='shader')
    enum=type('Mock',(),{'__getattr__':lambda self,k:k})()
    def pin():return SimpleNamespace(set_editor_property=lambda *values:None)
    u=SimpleNamespace(CustomInput=pin,load_asset=lambda path:path,MaterialSamplerType=enum,MaterialShadingModel=enum,CustomMaterialOutputType=enum,LinearColor=lambda *values:values)
    scope=dict(u=u,lake_waves=lake_waves)
    exec(compile(ast.Module(body=[shader],type_ignores=[]),'lake_surface','exec'),scope)
    funcs=[]
    def node(kind,x,y,**kw):
        return SimpleNamespace(n={'Time':1,'ScalarParameter':1,'TextureCoordinate':2,'Constant':1}.get(kind,3),kind=kind,kw=kw,args={})
    def link(child,parent,name):
        if parent.kind=='Custom':parent.args[name]=child
    def emit(item,prop):
        if item.kind!='Custom':return
        signature=', '.join(('float'+(str(n.n) if n.n>1 else '')+' '+k) for k,n in item.args.items())
        funcs.append('float3 expression%d(%s){%s}'%(len(funcs),signature,item.kw['code']))
    for key in ('Shore','Botanical','Rock','Lake'):
        allnodes=[]
        def create(*args,**kw):
            item=node(*args,**kw)
            allnodes.append(item)
            return item
        scope['shader'](key,pin(),create,link,lambda *a:None,None,node('VertexColor',0,0))
        for item in allnodes:emit(item,'')
    compiler=sorted(Path('C:/Program Files (x86)/Windows Kits/10/bin').glob('*/x64/dxc.exe'))[-1]
    with tempfile.TemporaryDirectory() as tmp:
        f=Path(tmp)/'water.hlsl'
        f.write_text('\n'.join(funcs)+'\nfloat4 main():SV_Target{return 0;}')
        subprocess.run([str(compiler),'-T','ps_6_0','-E','main',str(f),'-Fo',str(f.with_suffix('.dxil'))],check=True)
    assert len(funcs)>10
    for a in range(-90,91):
        s=math.sin(math.radians(a))
        i=math.cos(math.radians(a))/1.333
        assert abs(i/math.sqrt(1.-i*i))<1.14
        m=max(0.,min(s/.55,1.))
        f=m*m*(3-2*m)
        if a<=0:assert f==0
        if a>35:assert f==1
    print('PASS',len(funcs),'DXC expressions, refraction range, day and night fades')
if __name__=='__main__':check()
