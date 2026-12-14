// All lengths after conversion are kilometres. Each colour channel holds one
// independent 128^3 density field. Sample two adjacent slices with bilinear XY.
struct FBanks
{
    float density(Texture2D Tex, SamplerState S, float3 q, float family)
    {
        float3 coord = saturate(q)*127.;
        float z0 = min(126.,floor(coord.z));
        float2 tile = float2(frac(z0/16.)*16.,floor(z0/16.));
        float2 next = float2(frac((z0+1.)/16.)*16.,floor((z0+1.)/16.));
        float2 at = (coord.xy+.5)/128.;
        float3 low = Texture2DSampleLevel(Tex,S,(tile+at)/float2(16.,8.),0.).rgb;
        float3 high = Texture2DSampleLevel(Tex,S,(next+at)/float2(16.,8.),0.).rgb;
        float3 mass = lerp(low,high,coord.z-z0);
        return family<.5 ? mass.r : (family<1.5 ? mass.g : mass.b);
    }
};
FBanks sky;
float3 p = Pcm * .00001;
float t = Seconds;
float x = abs(p.x);
float h = p.z;
// Integrated displacement prevents the banks from jumping when the gust arrives.
float air = .001*Wind*t + Drift;
// Turbulent shelf underneath the convective towers. Envelope at the lifting
// condensation level, independently advected underside, low drifting scud.
float sheet=0.;
if(Front>.001 && h<1.85)
{
    float2 a = p.xy - float2(-air*.31,air*(.86+h*.24));
    float ripple=sin(a.x*2.15+a.y*.88)+.52*sin(a.y*6.7-a.x*2.1+.3*t);
    float base=.82+.081*ripple;
    float layer=smoothstep(base-.08,base+.18,h)*(1.-smoothstep(1.29,1.83,h));
    float3 bank=float3(.5+.47*sin(.63*a.x+.27*a.y),
                       .5+.45*sin(.62*a.y-.44*a.x),saturate((h-base+.15)*1.11));
    float lump=sky.density(Atlas,AtlasSampler,bank,1.);
    sheet=Front*layer*(.00056+.0024*lump+.00024*ripple);
}
float3 q;
float family;
float fade=1.;
// East-west rows meet in empty space. Keep the centre of the lake in sun.
if(x>=3.55 && x<7.06)
{
    float band=(p.y-air*(.90+.13*h)+1.60+(p.x<0.?1.21:0.))/3.68;
    float id=floor(band+.5);
    float r=frac((id+7.)*.618034);
    family=floor(frac((id+3.)*.706)*3.);
    float vertical=family<.5?1.88:1.55;
    q=float3(.5+1.24*(frac(band+.5)-.5),.5+(x-5.32-(r-.5)*.56)/2.50,(h-.80)/vertical);
    fade=.96-.22*r;
}
else if(x>=7.06 && x<12.5)
{
    float band=(p.y-air*(.74+.095*h)-.22)/3.23;
    float id=floor(band+.5);
    float r=frac(4.39+id*.754878);
    family=1.+floor(2.*frac(6.30+id*.33291));
    q=float3(.5+1.32*(.5-frac(band+.5)),.5+(x-9.34-(r-.5)*1.54)/2.83,(h-.84-.25*r)/(.91+.49*r));
    fade=.73;
}
else if(x>=1.55 && x<3.55)
{
    // A few detached wisps above the banks.
    float band=(p.y-air*(1.+.16*h)-.48)/4.91;
    float id=floor(band+.5);
    float r=frac(3.42+id*.419);
    family=2.;
    q=float3(.5+1.82*(frac(band+.5)-.5),.5+(x-2.59)/1.8,(h-1.45-.36*r)/.73);
    fade=.065;
}
else return sheet.xxx;
if(any(q<=0.)||any(q>=1.))return sheet.xxx;
// A band follows the prevailing wind. Smaller billows rise and curl in its lee.
// Bound every warp so it never reaches the edge of a neighbouring atlas cell.
float3 d=q.yzx*13.4+q.zxy*3.7+float3(.094,-.15,.082)*t;
float3 puff=sin(d+.66*sin(d.zxy*1.87+.063*t));
float3 curl=sin(d.yzx*3.09+puff*1.26-.24*t);
float3 tuft=sin(q.zxy*131.+curl*1.95+t*.37);
float edge=min(min(q.x,1.-q.x),min(min(q.y,1.-q.y),min(q.z,1.-q.z)));
q+=smoothstep(0.,.076,edge)*Turbulence*(.020*puff+.008*curl+.003*tuft);
float vapour=sky.density(Atlas,AtlasSampler,q,family);
float erosion=dot(tuft*curl,float3(.05,.034,.024));
float condensed=saturate(vapour*(1.+erosion)+min(erosion,0.)*.22);
float sigma=Content*fade*condensed+sheet;
return float3(sigma,sigma,sigma);
