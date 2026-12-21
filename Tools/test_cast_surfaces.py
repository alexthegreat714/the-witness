"""DXC check of the cast material custom nodes, plus installed asset references."""
import ast
from pathlib import Path
import subprocess, tempfile
import cast_surfaces as s
import groom

def shader_test():
    expressions=[
        ('float', 'float2 Coord', s.diffusion),
        ('float3','float3 Dye',s.fuzz),
        ('float','float3 Nap',s.nap_amount),
        ('float3','float2 UV,float2 Context',s.groom_finish),
        ('float3','float2 Coord',s.resident_finish),
        ('float3','float3 Tint,float2 UV,float2 Context',groom.colour)]
    look=ast.parse((Path(__file__).parent/'people_finish.py').read_text())
    comb,=[ast.literal_eval(node.args[1]) for node in ast.walk(look) if isinstance(node,ast.Call)
            and len(node.args)>1 and isinstance(node.args[0],ast.Constant) and node.args[0].value=='Greys and shaded roots']
    expressions.append(('float3','float3 Tint,float2 Coord',comb))
    compiler=sorted(Path('C:/Program Files (x86)/Windows Kits/10/bin').glob('*/x64/dxc.exe'))[-1]
    with tempfile.TemporaryDirectory() as t:
        shader=Path(t)/'cast.hlsl'
        shader.write_text('\n'.join(f'{out} shade{idx}({args}) {{ {body} }}'
                                 for idx,(out,args,body) in enumerate(expressions))+
                          '\nfloat4 main(float2 uv:TEXCOORD0):SV_Target {'
                          'float3 x=shade0(uv)+shade1(uv.xyx)+shade2(uv.xyx)+shade3(uv,uv)+shade4(uv);'
                          'return float4(x+shade5(uv.xyx,uv,uv)+shade6(uv.xyx,uv),1.);}')
        subprocess.run([compiler,'-T','ps_6_0','-WX','-Fo',shader.with_suffix('.dxil'),shader],check=True)
    print(f'{len(expressions)} custom skin, cloth and hair nodes passed DXC ps_6_0')

def installed():
    base=Path(__file__).resolve().parents[1]/'Unreal/Content/FirstCatch'
    for folder in (base/'Finish/People',base/'Banks/Performance'):
        for style in ('Young','Elder','Woman','Weathered','Dark'):
            material=(folder/'Surfaces'/('M_'+style+'.uasset')).read_bytes()
            assert s.PROFILE_NAME.encode() in material and b'Skin diffusion mask' in material
        for slot,text in (('Skin',b'Resident strand finish'),('Cloth',b'Dye on raised fibres')):
            assert text in (folder/'Surfaces'/('M_'+slot+'.uasset')).read_bytes()
    for style in ('Young','Weathered','Woman','Dark'):
        assert s.PROFILE_NAME.encode() in (base/'Banks/Performance/Surfaces'/('M_Grip_'+style+'.uasset')).read_bytes()
    assert b'Market strand finish' in (base/'Banks/Performance/Groom/Surfaces/M_Fibre.uasset').read_bytes()
    print('Saved skin profile, cloth and fibre material references passed')

if __name__=='__main__':
    shader_test()
    installed()
