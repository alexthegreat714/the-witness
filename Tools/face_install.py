"""Install a separate facial asset bank. No level writes or shared material edits."""
import sys,pickle
from pathlib import Path
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b,galilee_materials as m, people_finish as look
dest='/Game/FirstCatch/Banks/Performance'
def performance(name,node,link,prop,vertex,custom,uv):
    args={'U'+str(i):uv(i+1) for i in range(7)}
    args.update(Coord=uv(0),Tint=vertex,Seconds=node('Time',-1480,120))
    for k,label in enumerate(('Jaw','Roundness','Corner','BrowLift','Blink','EyeYaw','EyePitch','Market','Heading')):
        args[label]=node('ScalarParameter',-1250,1580+144*k,parameter_name=label,
                    use_custom_primitive_data=True,primitive_data_index=k,default_value=0.)
    code="""
        float id=floor((Coord.x+.2)/4.);
        float a=Seconds*(1.18+frac(id*.37)*.55)+.18*sin(Seconds*.95+id*3.)+.23*sin(.49*Seconds+id*7.8);
        float3 P=float3(U0.xy,U1.x)*sin(a)+float3(U1.y,U2.xy)*cos(a);
        P*=1.-Market;
        P+=float3(U3.xy,U4.x)*Jaw+float3(U4.y,U5.xy)*Corner;
        P.z+=U6.x*BrowLift;
    """
    if name in look.skin:
        code+="""
        float3 lift=(Tint.rgb-0.5019607843)*3.;
        P+=Blink*lift;
        float3 forwardAxis=float3(cos(Heading),sin(Heading),0.);
        P+=.57*Roundness*U6.y*forwardAxis;
        P-=float3(U4.y,U5.xy)*Roundness*.56;
        """
    elif name=='Cloth':
        args['Bind']=node('LocalPosition',-1510,250,included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS)
        code+="""
        // Mantle follows gravity with a loose, delayed response below the sash.
        float loose=(1.-smoothstep(67.,102.,Bind.z))*smoothstep(13.,18.,abs(Bind.x));
        float gust=sin(1.61*Seconds+.079*Bind.z+.08*Bind.y+id);
        P.xy+=loose*float2(.43*gust,.86*sin(.86*Seconds+.047*Bind.z+id)+.23*gust);
        """
    elif name=='Iris':
        code='return float3(U0.xy,U1.x)*EyeYaw+float3(U1.y,U2.xy)*EyePitch;'
    wpo=custom('Articulation in head space',code+'return P;' if name!='Iris' else code,-550,820,**args)
    transform=node('Transform',-250,790,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(wpo,transform,'')
    prop(transform,'WORLD_POSITION_OFFSET')
def shader(name,*args):
    old=m.folder
    m.folder=look.folder
    try:look.shader(name,*args,performance=performance)
    finally:m.folder=old
def main():
    with (tools/'baked/dialogue_faces.bin').open('rb') as f:bank=pickle.load(f)
    m.folder=dest
    mats={}
    for key in sorted({name.split('_')[-1] for name in bank}):
        m.surface(key,None,shader)
        mats[key]=u.load_asset(dest+'/Surfaces/M_'+key)
    for label,(data,anim) in bank.items():
        path=dest+'/Meshes/SM_'+label+'_B'
        mesh=b.mesh(label,data,path,anim)
        mesh.set_material(0,mats[label.split('_')[-1]])
        assert b.lib.save_loaded_asset(mesh,False)
        assert mesh.get_material(0) is not None
    u.log('CHECK performance bank %d sections, %d materials'%(len(bank),len(mats)))
if __name__=='__main__':main()
