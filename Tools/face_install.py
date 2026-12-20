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
    for k,label in enumerate(('BrowSide','LidTone','LipSide'),11):
        args[label]=node('ScalarParameter',-1540,3580+140*(k-11),parameter_name=label,
                    use_custom_primitive_data=True,primitive_data_index=k,default_value=0.)
    import resident_joint as joint
    args['Bind']=node('LocalPosition',-1510,250,included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    joint.inputs(node,args)
    code="""
        float id=floor((Coord.x+.2)/4.);
        float3 P=float3(0.,0.,0.);
        float2 browAxis=float2(-FrontY,FrontX);
        float across=lerp(dot(Bind.xy-float2(NeckX,NeckY),browAxis),Bind.y,Market);
        float bias=clamp(across*.46,-1.,1.);
        float pull=Corner+LipSide*bias;
        P+=float3(U3.xy,U4.x)*Jaw+float3(U4.y,U5.xy)*pull;
        P.z+=U6.x*(BrowLift+BrowSide*bias);
    """
    if name in look.skin:
        code+="""
        float3 lift=(Tint.rgb-0.5019607843)*3.;
        // The source closure only lowers the upper lid. Drive the lower
        // one independently, easing it out as the full blink takes over.
        float2 atlas=frac(Coord.xy);
        float side=abs(atlas.y-.51683);
        float z=atlas.x;
        float smile=saturate(pull);
        float tone=clamp(LidTone+.046*smile+.06*BrowSide*bias,0.,.25);
        float lid=saturate(.57*tone-.43*EyePitch);
        P+=lerp(lid,1.,Blink)*lift;
        // MPFB UV seams at the socket, oral cavity and neck have separate
        // islands. Fade local tissue offsets to zero on both sides.
        float width=1.-smoothstep(.055,.084,side);
        float mid=width*smoothstep(.8409,.8428,z)*(1.-smoothstep(.893,.9058,z));
        float2 rightAxis=lerp(browAxis,float2(0.,1.),Market);
        float3 forwardAxis=float3(cos(Heading),sin(Heading),0.);
        float2 rim=(float2(z,side)-float2(.8431,.033))*float2(229.,101.);
        float lower=mid*exp2(-dot(rim,rim))*(1.-Blink)*(.33*tone+.061*max(0.,EyePitch));
        float2 bag=(float2(z,side)-float2(.861,.043))*float2(54.,50.);
        float cheek=mid*exp2(-dot(bag,bag))*(.209*smile+.357*tone);
        float2 crease=(float2(z,side)-float2(.888,.031))*float2(72.,81.);
        float creaseIn=mid*exp2(-dot(crease,crease))*smile;
        P.z+=lower+cheek+.082*creaseIn;
        P.xy+=rightAxis*bias*(.30*cheek+.062*creaseIn);
        P+=forwardAxis*(.21*lower+.42*cheek-.082*creaseIn);
        float2 brow=(float2(z,side)-float2(.817,.021))*float2(59.,63.);
        float pinch=exp2(-dot(brow,brow))*max(0.,-BrowLift)*width;
        pinch*=smoothstep(.783,.801,z)*(1.-smoothstep(.828,.837,z));
        P.xy-=rightAxis*(.11*pinch*bias);
        // Lift the nasal wing with a stretched corner. For a rounded
        // vowel contract the philtrum and draw the chin pad forward.
        float2 ala=(float2(z,side)-float2(.875,.013))*float2(129.,143.);
        float flare=mid*exp2(-dot(ala,ala))*(.048*Jaw+.074*smile+.023*max(0.,-BrowLift));
        P.xy+=rightAxis*clamp(across,-1.,1.)*flare;
        P.z+=flare*.72;
        float2 upper=(float2(z,side)-float2(.894,.007))*float2(112.,105.);
        P.z+=mid*exp2(-dot(upper,upper))*(.055*smile-.061*Roundness);
        // Treat the corner pull as three directions. The same coefficient
        // for all three used to push the corners down on every O and
        // lift them into a smile on every E. Preserve depth at the beard
        // roots while letting the commissures slide across the dental arch.
        // These baked fields are shared by both sides of the oral UV cut.
        float3 cornerShape=float3(U4.y,U5.xy);
        float spread=dot(cornerShape.xy,rightAxis);
        float open=saturate(Jaw);
        float purse=max(0.,Roundness);
        float stretch=max(0.,-Roundness);
        float vowel=saturate(1.8*open);
        float release=open*(1.-.66*purse);
        P+=forwardAxis*(.57*Roundness*U6.y);
        P-=cornerShape*(.56*Roundness);
        P.xy+=rightAxis*spread*(.205*release+.16*pull-.22*Roundness);
        P.z+=cornerShape.z*(.374*Roundness+.153*release);
        // Let the bottom lip roll out as the mandible recedes. The upper
        // vermilion turns up on a spread vowel and tucks under on a purse.
        // Gate by aperture to retain closed bilabials. U6.y is zero on
        // teeth, so these corrections never translate the dental arch.
        float lowerLip=saturate(-U4.x*.81);
        float lip=vowel*U6.y;
        P+=forwardAxis*lip*(.164*lowerLip+.051*purse-.069*stretch);
        P.z+=lip*lerp(.084*stretch-.067*purse,.076*purse-.038*release,lowerLip);
        // The soft fold outside the lip pulls back on a broad syllable,
        // then fills out as the corners come together. It stays outside
        // the oral cut, with no displacement on the lower-lip seam.
        float2 hollow=(float2(z,side)-float2(.899,.041))*float2(55.,64.);
        float fold=width*exp2(-dot(hollow,hollow))*smoothstep(.023,.034,side);
        fold*=smoothstep(.848,.866,z)*(1.-smoothstep(.933,.952,z));
        float recoil=.102*release+.079*stretch+.085*pull-.073*purse;
        P+=forwardAxis*(-fold*recoil);
        P.xy+=rightAxis*(bias*fold*recoil*.52);
        P.z+=fold*(.061*pull-.105*release);
        float2 pad=(float2(z,side)-float2(.935,.0))*float2(69.,44.);
        float chin=exp2(-dot(pad,pad))*width*smoothstep(.9125,.923,z)*(1.-smoothstep(.947,.96,z));
        float tension=.085*Roundness+.047*max(0.,-pull)+.064*vowel*(1.-open);
        P+=forwardAxis*(chin*(tension-.054*Jaw));
        P.z+=chin*(tension-.085*Jaw);
        """
    elif name=='Cloth':
        code+="""
        // Mantle follows gravity with a loose, delayed response below the sash.
        float loose=(1.-smoothstep(67.,102.,Bind.z))*smoothstep(13.,18.,abs(Bind.x));
        float gust=sin(1.61*Seconds+.079*Bind.z+.08*Bind.y+id);
        P.xy+=loose*float2(.43*gust,.86*sin(.86*Seconds+.047*Bind.z+id)+.23*gust);
        """
    elif name=='Iris':
        code='''
        float3 omega=float3(0.,-EyePitch,EyeYaw);
        float3 turn=float3(U0.xy,U1.x)*EyeYaw+float3(U1.y,U2.xy)*EyePitch;
        return turn+.5*cross(omega,turn);
        '''
    if name!='Iris':
        code+='float3 detailDelta=P; P+=(float3(U0.xy,U1.x)*ReachS+float3(U1.y,U2.xy)*ReachC)*(1.-Market);'+joint.JOINT
    wpo=custom('Articulation in head space',code,-550,820,**args)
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
