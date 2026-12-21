"""Capernaum market. Local finish overrides for the existing Kinneret graphs.

Map provenance lives in ArtSource/{,Market/}sources.json. All new scan
layers use the existing Poly Haven CC0 sets. No new third-party assets.
"""

APRONDST = '/Game/FirstCatch/MarketRoad/Maps/ApronRough'
NEAR = ('Timber','Masonry','Limewash','Canvas')


def apron(pos,fx,tex):
    uv=fx('Market contact atlas in centimetres',"""
        return saturate((P.xy+float2(6656,1024))/float2(8192,2048));
    """,-2140,2680,2,P=pos)
    return tex('Apron','Rough',-1750,2680,uv)


def earth_color(fx,soil,fine,dirt,contact):
    return fx('Stall footings, swept edges and covered earth',"""
        float3 m=saturate(C.rgb);
        float stain=saturate(m.b*.74 + m.g*.44);
        // Dust blown away from the open lane gathers in sheltered pockets.
        float dust=saturate(.18+1.1*Grit.r-.55*Sand.g);
        float3 dry=lerp(float3(.81,.73,.62),float3(1.07,1.02,.94),dust);
        float3 c=Soil.rgb*lerp(1.,dry,stain);
        return c*(1.-.31*m.r-.063*m.g-.075*m.b);
    """,130,-1180,Soil=soil,Grit=fine,Sand=dirt,C=contact)


def earth_response(fx,rough,ao,contact):
    rough=fx('Packed earth and loose matter under counters',"""
        return lerp(R,saturate(.93-.10*C.r),saturate(.66*C.b+.22*C.g));
    """,100,2120,1,C=contact,R=rough)
    ao=fx('Indirect visibility at pegs, posts, packed stone and eaves',"""
        return A*(1.-.62*C.r)*(1.-.18*C.g)*(1.-.31*C.b);
    """,100,2420,1,C=contact,A=ao)
    return rough,ao


def dress(name,pos,coord,vertex,fx,tex,prop,old_color,old_normal,old_rough):
    # UV0 starts from zero on every plank, door leaf and house. Phase the
    # grain by physical position. The .y axis follows the length of a pole.
    site=fx('Market extent and rain splash above local grade',"""
        float lane=smoothstep(-6375.,-6000.,P.x)*(1.-smoothstep(765.,1100.,P.x))*
            (1.-smoothstep(675.,948.,abs(P.y)));
        float h=P.z-max(-P.x-3100.,0.)*.018;
        float mottling=sin(.115*P.x+.14*P.y)+.71*sin(.26*P.y-.213*P.x);
        return float3(lane,h,mottling);
    """,-2900,1650,P=pos)
    mineral_uv=fx('Gravity streaks, local lime scale and patches',"""
        return float2(P.x*.0053+P.y*.0067, P.z*.004+.00067*P.x-.00087*P.y);
    """,-2800,2100,2,P=pos)
    stains=tex('Lime','Color',-2320,2110,mineral_uv)
    # Split the broad facade sheets from individually modelled stones by
    # surface area per UV unit. This prevents a wall photograph, complete
    # with tiny mortar lines, repeating across every single chipped block.
    if name=='Masonry':
        is_block=fx('Individual stone or broad unbroken wall',"""
            float2 dx=ddx(UV),dy=ddy(UV);
            float area=max(1.e-8,abs(dx.x*dy.y-dx.y*dy.x));
            float cm2=length(cross(ddx(P),ddy(P)))/area;
            return 1.-smoothstep(8800.,32000.,cm2);
        """,-2480,1390,1,P=pos,UV=coord)
    transforms={
        'Timber':"""
            // brown_planks_03 has vertical fibres. Prefer the original
            // transverse cut of weathered_brown_planks on flat table tops.
            return UV*float2(.63,.52)+float2(P.x*.0014+P.y*.0016,P.z*.0017)+.13;
        """,
        'Masonry':"""
            return UV*.50+float2(P.x*.0026+P.y*.0021, P.z*.0024)+.09;
        """,
        'Limewash':"""
            return UV*.67+float2(P.x*.0023+P.y*.0019, P.z*.0012)+.19;
        """,
        'Canvas':"""
            return UV*2.76+float2(.0005*P.x,.0007*P.y);
        """,
        'Mud':"""
            return UV*float2(1.61,.70)+float2(P.x*.0009,P.y*.0009);
        """
    }
    uv=fx('Continuity on the '+name,transforms[name],-2590,2490,2,UV=coord,P=pos)
    scan={'Timber':'Reed','Masonry':'Rock','Limewash':'Lime','Canvas':'Sail','Mud':'Lime'}[name]
    base=tex(scan,'Color',-1970,2530,uv)
    normal=tex(scan,'Normal',-1970,2870,uv)
    rough=tex(scan,'Rough',-1970,3210,uv)
    if name=='Timber':
        m=fx('End grain, suspended beams and flat boards',"""
            float3 n=cross(ddx(P),ddy(P));
            return 1.-smoothstep(.68,.95,abs(n.z)/max(1.e-8,length(n)));
        """,-2000,1410,1,P=pos)
    elif name=='Masonry':
        m=is_block
    elif name=='Mud':
        # The vessel UV is one turn around the wall and one unit per 50cm
        # of height. Keep the treatment off the mud roof and courtyard oven.
        m=fx('Hand thrown walls and collars',"""
            return 1.-smoothstep(115.,139.,S.y);
        """,-1950,1290,1,S=site)
    else:
        m=fx('Coverage','return 1.;',-1870,1450,1,S=site)
    wear=fx('Mineral seepage, mortar stains and sun bleaching',"""
        float grit=saturate(2.3*Stain.g+.05*S.z);
        float mineral=saturate(.62+3.3*(.17-Stain.g));
        float toe=1.-smoothstep(-4.,48.,S.y+S.z*4.+(grit-.5)*19.);
        return float3(toe,mineral,grit);
    """,-1350,1800,S=site,Stain=stains)
    style={
        'Timber':"""
            float3 split=B.rgb*V.rgb*float3(.87,.69,.55);
            float3 c=lerp(Old.rgb,split,.96*M);
            float3 bleached=float3(.144,.101,.065)*V.rgb;
            c=lerp(c,bleached,.18*W.y);
            return c*(.89+.32*W.z)*(1.-.44*W.x);
        """,
        'Masonry':"""
            float3 stone=clamp(B.rgb*float3(15.,17.,21.),.026,.52)*V.rgb;
            float3 oldBlock=Old.rgb*float3(.99,1.,1.04);
            float3 c=lerp(oldBlock,stone,.87*M);
            c=lerp(c,float3(.168,.137,.098)*V.rgb,.26*W.z);
            return c*(.81+.43*W.z)*(1.-.39*W.x);
        """,
        'Limewash':"""
            float3 lime=B.rgb*V.rgb*float3(1.08,1.17,1.41);
            float3 c=lerp(Old.rgb,lime,.47+.43*W.y);
            return c*(.87+.31*W.z)*(1.-.46*W.x);
        """,
        'Canvas':"""
            float3 dye=V.rgb*B.rgb*float3(.91,.89,.94);
            float3 c=lerp(Old.rgb,dye,.34);
            float fade=saturate(.16*W.z+.08*W.y);
            return lerp(c,float3(.212,.173,.121),fade*.52)*(.92+.11*W.z);
        """,
        'Mud':"""
            float throwing=sin(UV.y*162.+.31*sin(UV.x*6.283))*.045;
            float firing=saturate(.25+1.22*B.g+.18*W.z);
            float3 c=Old.rgb*lerp(float3(.65,.60,.57),float3(1.41,1.51,1.65),firing);
            float3 dust=lerp(c,float3(.175,.117,.068),.26*W.x+.11*W.z);
            return lerp(Old.rgb,dust*(1.+throwing-.24*W.x),M);
        """
    }
    c=fx('Weathered street '+name,style[name],-830,1750,
         V=vertex,B=base,W=wear,M=m,UV=coord,Old=old_color)
    prop(fx('Street albedo','return lerp(Before.rgb,After.rgb,S.x);',170,-290,
            Before=old_color,After=c,S=site),'BASE_COLOR')
    # All these scans have DirectX tangent normals. Reweight slopes before
    # blending so the exposed basalt does not inherit old photo mortar.
    blend={'Timber':'.89','Masonry':'.86','Limewash':'.68','Canvas':'.26','Mud':'.18'}[name]
    relief=fx('Tangent detail of '+name,
              'return normalize(lerp(A.rgb,B.rgb,S.x*M*'+blend+'));',
              120,480,A=old_normal,B=normal,M=m,S=site)
    prop(relief,'NORMAL')
    matte={'Timber':'.42','Masonry':'.55','Limewash':'.58','Canvas':'.65','Mud':'.44'}[name]
    prop(fx('Scan roughness and ground pickup',"""
        float r=clamp("""+matte+"""+.36*R.r+.08*W.x,.43,.94);
        return lerp(A,r,S.x*M*.78);
    """,120,180,1,A=old_rough,R=rough,M=m,W=wear,S=site),'ROUGHNESS')
    prop(fx('Foot of wall and cloth contact',"""
        return 1.-S.x*W.x*M*(.16+.19*W.y);
    """,120,1110,1,W=wear,S=site,M=m),'AMBIENT_OCCLUSION')
