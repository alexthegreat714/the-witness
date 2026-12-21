"""Shared resident bind-space pose. All geometry uses the very same joint.
CPD 0..10 is the expression, 10..16 the root gait. Market portraits have a
separate skeletal head, with no resident neck axis, so this pass is inert there.
"""
CONTROL_NAMES = ('ReachS','ReachC','ReachS2','ReachC2',
                 'NeckX','NeckY','NeckZ','CarryX','CarryY','CarryZ',
                 'HeadYaw','HeadPitch','FrontX','FrontY','CloseLids',
                 'LeanFore','ShiftSide','RibTurn','RibRoll')

def inputs(node, args):
    for i,label in enumerate(CONTROL_NAMES,17):
        args[label]=node('ScalarParameter',-1610,1600+112*(i-17),parameter_name=label,
            use_custom_primitive_data=True,primitive_data_index=i,default_value=0.)
    return args

# Resident UV2..7 contain only the two harmonics of the hands, clothing and body.
# UV1..7 of a speaking face have a different layout. Never use those as body motion.
POSE="""
    float3 P=float3(U0.xy,U1.x)*ReachS+float3(U1.y,U2.xy)*ReachC;
    P+=float3(U3.xy,U4.x)*ReachS2+float3(U4.y,U5.xy)*ReachC2;
"""
# Rotate each vertex about the same bind pivot, then translate with the spine.
# Keep the eyes, brows and cranium rigid, with a soft transition at the collar.
JOINT="""
    float3 axisF=float3(FrontX,FrontY,0.);
    float3 axisR=float3(-FrontY,FrontX,0.);
    float3 neck=float3(NeckX,NeckY,NeckZ);
    float3 rel=Bind.xyz-neck;
    float follow=saturate(dot(axisF,axisF))*smoothstep(-4.,4.,rel.z);
    float sy,cy,sp,cp;
    sincos(HeadYaw,sy,cy);
    sincos(HeadPitch,sp,cp);
    float3 jointVertex=rel+detailDelta;
    float forward=dot(jointVertex,axisF), sideways=dot(jointVertex,axisR);
    float front=cp*forward+sp*jointVertex.z;
    float3 rotated=axisF*(cy*front-sy*sideways)+axisR*(sy*front+cy*sideways);
    rotated.z=cp*jointVertex.z-sp*forward;
    float3 skull=rotated-rel+float3(CarryX,CarryY,CarryZ);
    // The spine carries the entire assembled head, including the two eyes.
    // Anchor at the ankles, turn above the belt, and rotate the shoulders
    // and skull as one rigid unit above the clavicles.
    float3 baseOffset=lerp(P,skull,follow);
    float3 posture=rel+baseOffset;
    float stance=saturate(dot(axisF,axisF))*smoothstep(-112.,-4.,rel.z);
    float ribs=saturate(dot(axisF,axisF))*smoothstep(-55.,-10.,rel.z);
    sincos(RibRoll,sp,cp);
    sincos(RibTurn,sy,cy);
    float chest=dot(posture,axisF);
    float sideDist=dot(posture,axisR);
    float rolled=cp*sideDist-sp*posture.z;
    float3 torso=axisF*(cy*chest-sy*rolled)+axisR*(sy*chest+cy*rolled);
    torso.z=sp*sideDist+cp*posture.z;
    return baseOffset+ribs*(torso-posture)+stance*(axisF*LeanFore+axisR*ShiftSide);
"""

def eye_or_hair(name,args,node):
    if name not in ('Skin','Iris'):return ''
    for k,label in enumerate(('Jaw','Roundness','Corner','BrowLift','Blink','EyeYaw','EyePitch')):
        if name=='Skin' and k>2:continue
        if name=='Iris' and k<5:continue
        args[label]=node('ScalarParameter',-1970,1980+145*k,parameter_name=label,
                    use_custom_primitive_data=True,primitive_data_index=k,default_value=0.)
    if name=='Iris':
        return """
        // Use the actual left/right centre in mesh space. A second-order
        // correction holds the cornea against the socket even at extreme gaze.
        float3 arm=(Tint.rgb*255.-128.)*.02;
        float3 omega=float3(FrontY*EyePitch,-FrontX*EyePitch,EyeYaw);
        float3 moveEye=cross(omega,arm);
        detailDelta=moveEye+.5*cross(omega,moveEye);
        """
    return """
        // The lower jaw carries the beard. The upper lip only follows
        // rounding. The encoded scalp stays fixed to the cranium.
        float beard=step(2.99,Coord.y)*(1.-step(3.99,Coord.y));
        float lip=step(3.99,Coord.y);
        float3 faceF=float3(FrontX,FrontY,0.);
        float3 faceR=float3(-FrontY,FrontX,0.);
        float r=dot(Bind.xyz-float3(NeckX,NeckY,NeckZ),faceR);
        float midline=1.-smoothstep(1.8,7.,abs(r));
        float down=beard*(.17+.83*midline)*Jaw;
        float3 followJaw=faceF*(-.43*down+.24*lip*Roundness);
        followJaw.z=-1.19*down+.14*lip*Corner;
        detailDelta=followJaw+faceR*(.15*Corner*lip*clamp(r,-1.,1.));
    """

def resident(name,skin,node,link,prop,vertex,custom,uv,u):
    args={'U'+str(k):uv(k+2) for k in range(6)}
    args.update(Tint=vertex,Coord=uv(0),Bind=node('LocalPosition',-1610,1330,
        included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS))
    inputs(node,args)
    code=POSE+'float3 detailDelta=float3(0.,0.,0.);\n'
    if name in skin:
        code+="""
        float id=floor((Coord.x+.2)/4.);
        float3 morph=(Tint.rgb-.5019607843)*float3(2.54,1.72,3.64);
        float az=(id<1.5?.595:id<2.5?3.60:id<3.5?-1.10:id<4.5?-1.82:id<5.5?1.955:id<6.5?-1.495:-2.16);
        detailDelta=CloseLids*float3(morph.x*cos(az)-morph.y*sin(az),morph.x*sin(az)+morph.y*cos(az),morph.z);
        """
    code+=eye_or_hair(name,args,node)
    if name in skin or name=='Cloth':
        import street_binding as street
        code+=street.add(args,node,uv)+street.connect(JOINT)
    else:code+=JOINT
    offset=custom('Resident joint',code,-530,780,**args)
    world=node('Transform',-210,790,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
               transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(offset,world,'')
    prop(world,'WORLD_POSITION_OFFSET')
