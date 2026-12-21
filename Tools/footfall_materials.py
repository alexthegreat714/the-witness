"""Add two locomotion materials in their own folder without changing the level."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_materials as m
import people_finish as look

def gait(name,node,link,prop,vertex,custom,uv):
    args={'U'+str(i):uv(i+2) for i in range(6)}
    args.update(Tint=vertex,Coord=uv(0),Seconds=node('Time',-1480,120),
                Bind=node('LocalPosition',-1510,250,included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS))
    for i,label in enumerate(('FootX','FootY','AxisX','AxisY','Swing','LeftLift','RightLift')):
        args[label]=node('ScalarParameter',-1250,1580+144*i,parameter_name=label,
                         use_custom_primitive_data=True,primitive_data_index=10+i,default_value=0.)
    # Resident geometry was baked facing different directions. Market roots use +X.
    import resident_joint as joint
    joint.inputs(node,args)
    code=joint.POSE+"""
        float id=floor((Coord.x+.2)/4.);
        float2 axis=float2(AxisX,AxisY);
        float lateral=dot(Bind.xy-float2(FootX,FootY),float2(-AxisY,AxisX));
        float side=clamp(lateral/3.4,-1.,1.);
        float weight=1.-smoothstep(13.,60.,Bind.z);
        float lift=lerp(LeftLift,RightLift,side*.5+.5);
    """
    if name=='Cloth':
        code+="""
        side=clamp(lateral/15.,-1.,1.);
        weight=(1.-smoothstep(12.,76.,Bind.z))*.80;
        lift*=.40;
        float wave=sin(.89*Seconds+.053*Bind.z+id)+.27*sin(2.6*Seconds+.22*lateral);
        float slip=1.-smoothstep(46.,80.,Bind.z);
        P.xy+=float2(-AxisY,AxisX)*slip*(.62*wave+.048*Swing);
        """
    code+="""
        P.xy+=axis*Swing*side*weight;
        P.z+=lift*weight;
        float3 detailDelta=float3(0.,0.,0.);
    """+joint.eye_or_hair(name,args,node)
    if name=='Cloth':
        import street_binding as street
        code+=street.add(args,node,uv)+street.connect(joint.JOINT)
    else:code+=joint.JOINT
    offset=custom('Stride in bind space',code,-555,825,**args)
    world=node('Transform',-240,800,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
               transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(offset,world,'')
    prop(world,'WORLD_POSITION_OFFSET')

def shader(name,*args):
    path=m.folder
    m.folder=look.folder
    try:look.shader(name,*args,performance=gait)
    finally:m.folder=path

def install():
    m.folder='/Game/FirstCatch/Banks/Footfall'
    for key in ['Cloth','Skin']:
        m.surface(key,None,shader)
        assert m.lib.does_asset_exist(m.folder+'/Surfaces/M_'+key)
    u.log('CHECK Footfall materials saved')
if __name__=='__main__':install()
