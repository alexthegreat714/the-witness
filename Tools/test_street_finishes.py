"""Verify contact registration and compile the actual generated custom HLSL."""
from pathlib import Path
from types import SimpleNamespace
import sys, subprocess, tempfile, ast, hashlib
import numpy as np
import cv2
import street_bake as bake
import street_finishes as street

TOOLS=Path(__file__).resolve().parent
UE=TOOLS.parent/'Unreal/Content'


def contacts():
    data=cv2.imread(str(bake.PNG))[:,:,::-1]
    assert data.shape==(1024,4096,3)
    assert not (data[:8].any() or data[-8:].any() or data[:,:8].any() or data[:,-230:].any())
    def sample(x,y):
        return data[(y-bake.TOP)//2,(x-bake.LEFT)//2]
    for x in (-1635,-1315):
        for y in (201,376):
            assert sample(x,y)[0]>229,(x,y)
    for x in (-1557,-1363):
        for y in (229,283):
            assert sample(x,y)[0]>190,(x,y)
    for x in (2,106):
        for y in (117,161):
            assert sample(x,y)[0]>125,(x,y)
    assert sample(-1460,256)[1]>180 and sample(-1460,256)[2]>215
    assert max(sample(-1460,100))<16
    assert data[487:537].mean((0,1))[0]<4
    if '--rebake' in sys.argv:
        assert np.array_equal(data,bake.bake())
    print('PASS lane contacts, empty road, shelter and no bleeding beyond atlas')


def graphs():
    # Invoke the production Python graph exactly. Each Custom input's type
    # follows the upstream node and each texture reference must resolve.
    module=ast.parse((TOOLS/'finish_surfaces.py').read_text())
    shader=next(n for n in module.body if getattr(n,'name',None)=='shader')
    enum=type('Enum',(),{'__getattr__':lambda self,k:k})()
    def asset(path):
        assert path.startswith('/Game/')
        if path!=street.APRONDST:
            assert (UE/(path[6:]+'.uasset')).exists(),path
        return path
    def pin():
        return SimpleNamespace(set_editor_property=lambda k,v:None)
    unreal=SimpleNamespace(CustomInput=pin,load_asset=asset,
        MaterialSamplerType=enum,CustomMaterialOutputType=enum)
    mock=SimpleNamespace(lib=SimpleNamespace(does_asset_exist=lambda path:True))
    scope=dict(u=unreal,m=mock,street_fx=street,FOLDER='/Game/FirstCatch/Finish/Near')
    exec(compile(ast.Module(body=[shader],type_ignores=[]),'finish_surfaces','exec'),scope)
    expressions=[]
    def output(n):
        return 'float'+(str(n) if n>1 else '')
    for material in (*street.NEAR,'Mud','VergeSoil','Walk','Hull','Shell'):
        nodes=[]
        props={}
        def node(what,x,y,**kw):
            n={'Time':1,'Constant':1,'TextureCoordinate':2}.get(what,3)
            if what=='Custom':
                n=int(kw['output_type'][-1])
                obj=SimpleNamespace(code=kw['code'],args={},n=n)
                nodes.append(obj)
                return obj
            return SimpleNamespace(n=n)
        def link(a,b,key):
            if key=='UVs':assert a.n==2
            else:b.args[key]=a.n
        def prop(a,key):
            assert key not in props
            props[key]=a.n
        scope['shader'](material,None,node,link,prop,
             lambda *a:node('TextureSample',0,0),node('VertexColor',0,0))
        assert props['BASE_COLOR']==props['NORMAL']==3
        assert props['ROUGHNESS']==1
        if material in (*street.NEAR,'Mud','VergeSoil'):assert props['AMBIENT_OCCLUSION']==1
        if material=='Canvas':assert props['WORLD_POSITION_OFFSET']==3
        for i,obj in enumerate(nodes):
            sig=', '.join(output(n)+' '+k for k,n in obj.args.items())
            expressions.append(f'{output(obj.n)} {material}{i}({sig}) {{ {obj.code} }}')
    dxc=sorted(Path('C:/Program Files (x86)/Windows Kits/10/bin').glob('*/x64/dxc.exe'))
    if not dxc:
        print('Graph wiring passed. DXC missing, HLSL compilation skipped.')
        return
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'surface.hlsl'
        path.write_text('\n'.join(expressions)+'\nfloat4 main():SV_Target {return 0;}')
        subprocess.run([dxc[-1],'-T','ps_6_0','-WX','-Fo',path.with_suffix('.dxil'),path],check=True)
    print('PASS 9 material graphs and',len(expressions),'DXC expressions')


def installed():
    src=(UE/'FirstCatch/MarketRoad/Maps/ApronRough.uasset').read_bytes().lower()
    assert hashlib.md5(bake.PNG.read_bytes()).hexdigest().encode() in src
    assert b'ApronRough' in (UE/'FirstCatch/Verge/Surfaces/M_VergeSoil.uasset').read_bytes()
    for name in (*street.NEAR,'Mud'):
        base='Galilee' if name=='Mud' else 'FirstCatch/Finish/Near'
        mat=(UE/base/'Surfaces'/('M_'+name+'.uasset')).read_bytes()
        assert b'LimeColor' in mat and b'Weathered street' in mat,name
    print('PASS Kinneret asset bindings and source checksum')


if __name__=='__main__':
    contacts()
    graphs()
    if '--installed' in sys.argv:installed()
