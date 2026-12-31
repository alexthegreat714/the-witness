// Pattern coordinates are in centimetres. Positive winding is the front
// panel. Store each stitch as a triangle attachment, never a world decal.
struct Needlework
{
    struct Tack { Tri face; float a,b,c,h,u,v,dye,dust; };
    struct Piece { Tri face; int slot; };
    struct Wear {float stripe,dust,heat,grain,raise,curl;};
    std::vector<Tack> tacks;
    std::vector<Piece> pieces;
    std::vector<Wear> wear;
    float sweat=0,shownSweat=0;
    static float sat(float v){return std::clamp(v,0.f,1.f);}
    static float noise(unsigned n)
    {
        n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;
        return float(n&65535u)/65535.f;
    }
    // These three folded work guards are fitted to the sewn UVs. They share
    // the original solver, so the hem moves as the wearer walks or kneels.
    enum class Apron { Fish, Pottery, PotteryShort, None };
    void Sew(const Pattern& cut,unsigned key,bool player,Apron apron=Apron::None)
    {
        struct Template { float belt,top,base,drop; };
        static constexpr Template cuts[]={
            #include "LakeFabricCuts.inl"
        };
        const auto* guard=apron==Apron::None?nullptr:&cuts[int(apron)];
        const bool fish=apron==Apron::Fish;
        const auto& verts=cut.vertices;
        float width=0,length=0;
        for(auto& v:verts){width=std::max(width,12.f*v.uv[0]);length=std::max(length,12.f*v.uv[1]);}
        float seed=noise(key)*6.28f;
        wear.reserve(verts.size());
        for(unsigned i=0;i<verts.size();++i)
        {
            const Vertex& v=verts[i];
            const float x=v.uv[0]*12,y=v.uv[1]*12,u=std::abs(x);
            const float hem=sat(1.f-(length-y)*.4f),cuff=sat(1.f-(width-u)*.5f);
            const float collar=sat(1.f-std::abs(std::sqrt(x*x+y*y)-7.7f)*.34f);
            const float waist=sat(1.f-std::abs(y-(guard?guard->belt:length*.455f-4.f))*.072f);
            const float stock=sat(1.f-std::abs(u-14.f)*.415f);
            const float heat=sat(1.15f-y*.036f)*sat(1.36f-u*.095f)+sat(1.f-std::abs(u-27.f)*.14f)*sat(1.f-std::abs(y-20.f)*.09f);
            float grain=noise(key+i*163u),slub=std::sin(x*.39f+seed+std::sin(.2f*y))*.5f+.5f;
            const float stitch=std::max(collar,std::max(hem,cuff));
            const float band=.55f*v.dye[0]+.29f*stock;
            const float lighter=grain*.11f+.065f*slub;
            const float fade=sat((y-length+37.f+slub*6.f)*.033f);
            // Work wear is strongest on the working sleeve, with a second
            // ridge a few cm in from the fold. Keep it fixed in panel UVs.
            const float roll=guard?sat(1.f-std::abs(width-u-3.4f)*.41f)*(x>0?.67f:1.f):0.f;
            const float soil=sat(.59f*v.dye[1]+lighter+fade*fade*(.21f+.32f*grain)+.09f*cuff+
                (fish?.07f:.24f)*roll*(.44f+.56f*slub));
            const float pleat=.5f+.5f*std::sin(x*1.41f+seed+.36f*std::sin(y*.67f));
            const float pull=waist*pleat;
            wear.push_back({sat(band+stitch*.63f+pull*.18f+heat*.19f+grain*.071f+roll*.27f),
                            soil,heat,grain,.24f*stitch+.22f*pull+.055f*grain+.43f*roll,
                            (grain-.5f)*.072f+(pleat-.5f)*waist*.13f});
        }
        // A small spatial index in the cut panels avoids scanning every
        // triangle each time a seam is laid.
        std::vector<std::vector<Tri>> cells(2*26*36);
        auto cell=[](float x,float y,bool front){return (front?936:0)+std::clamp(int(y*.25f),0,35)*26+std::clamp(int((x+50)*.25f),0,25);};
        for(Tri f:cut.faces)
        {
            const auto* a=verts[f.a].uv;const auto* b=verts[f.b].uv;const auto* c=verts[f.c].uv;
            bool front=(b[0]-a[0])*(c[1]-a[1])>(b[1]-a[1])*(c[0]-a[0]);
            int lo=cell(12*std::min({a[0],b[0],c[0]}),12*std::min({a[1],b[1],c[1]}),front);
            int hi=cell(12*std::max({a[0],b[0],c[0]}),12*std::max({a[1],b[1],c[1]}),front);
            for(int j=lo;j<=hi;j+=26)for(int k=0;k<=hi%26-lo%26;++k)cells[j+k].push_back(f);
        }
        auto pin=[&](bool front,float x,float y,float h,float tone,float dust)
        {
            for(Tri f:cells[cell(x,y,front)])
            {
                auto* a=verts[f.a].uv;auto* b=verts[f.b].uv;auto* c=verts[f.c].uv;
                float sx=x/12-a[0],sy=y/12-a[1],bx=b[0]-a[0],by=b[1]-a[1],cx=c[0]-a[0],cy=c[1]-a[1];
                const float det=bx*cy-by*cx;
                if(std::abs(det)<1.e-9f)continue;
                float inv=1.f/det;
                float bb=(sx*cy-sy*cx)*inv,cc=(bx*sy-by*sx)*inv,aa=1-bb-cc;
                if(std::min({aa,bb,cc})<-.0002f)continue;
                tacks.push_back({f,aa,bb,cc,h,(x-.23f*y)/10.f,(y+.23f*x)/10.f,tone,dust});
                return int(tacks.size()-1);
            }
            return -1;
        };
        auto quad=[&](bool front,int a,int b,int c,int d,int slot)
        {
            if(std::min({a,b,c,d})<0)return;
            pieces.push_back({front?Tri{a,c,b}:Tri{a,b,c},slot});
            pieces.push_back({front?Tri{a,d,c}:Tri{a,c,d},slot});
        };
        auto dash=[&](bool front,float x,float y,float dx,float dy,float radius,float h,float tone)
        {
            float sc=radius/std::sqrt(dx*dx+dy*dy),px=-dy*sc,py=dx*sc;
            auto dot=[&](float u,float v){return pin(front,u,v,h,tone,.09f);};
            quad(front,dot(x-px,y-py),dot(x+dx-px,y+dy-py),dot(x+dx+px,y+dy+py),dot(x+px,y+py),1);
        };
        // Paired shoulder bands and binding stitches at the sleeve openings.
        for(bool front:{false,true})for(int side:{-1,1})
        {
            for(int j=0;j<23;++j)
            {
                float r=noise(key+j*37u);
                dash(front,side*(13.04f+.10f*r),1.f+j*2.08f,.09f*side,1.21f+.16f*r,.135f,.135f,.70f);
            }
            for(int j=0;j<12;++j)
                dash(front,side*(width-1.26f),.5f+j*1.58f,.09f*side,1.01f,.18f,.18f,.5f);
            for(int j=0;j<16;++j)
                dash(front,side*(.6f+j*1.8f),length-1.29f,side*1.02f,.09f,.16f,.22f,.66f);
        }
        // Darn a single weak spot, with alternate grain, uneven edges and a
        // separate line of small whip stitches. Cloth below remains continuous.
        auto patch=[&](bool front,float x,float y,int side)
        {
            int grid[9][8];
            for(int j=0;j<9;++j)for(int i=0;i<8;++i)
            {
                float w=noise(key+j*17u+i*229u);
                float a=x+i*1.29f+side*j*.17f+.22f*w,b=y+j*1.36f-side*i*.15f+.25f*w;
                bool edge=!i||i==7||!j||j==8;
                grid[j][i]=pin(front,a,b,.19f+(edge?.14f:.04f)*w,edge?.94f:.58f+w*.21f,.24f);
                if(i&&j)quad(front,grid[j-1][i-1],grid[j-1][i],grid[j][i],grid[j][i-1],1);
                if(!i||i==7)dash(front,a-.33f,b-.12f,.62f,.29f,.115f,.37f,.19f);
                else if(!j||j==8)dash(front,a-.13f,b-.31f,.32f,.67f,.12f,.39f,.16f);
            }
        };
        if(player)patch(false,-10.f,23.f,-1);
        else if((key&3u)!=1u)patch(true,3.5f,20.f+noise(key+19)*10.f,1);
        else patch(false,-6.f,length-32.f,1);
        if(guard)
        {
            // Front panel only. Tuck the top into the sash, fan out at the
            // waist and let the thicker folded edge stand away from the skirt.
            // A fine grid follows the original cloth even over gathered folds.
            constexpr int cols=28,rows=28;
            int above[cols+1]={};
            const float lean=(noise(key+731u)-.5f)*2.8f;
            for(int j=0;j<=rows;++j)
            {
                const float down=float(j)/rows;
                const float half=guard->top+(guard->base-guard->top)*down;
                int prev=-1,corner=-1;
                for(int k=0;k<=cols;++k)
                {
                    const float s=2.f*k/cols-1.f;
                    const float x=half*s+lean*down;
                    const float wave=std::sin(s*12.12f+seed+.67f*down);
                    const float y=guard->belt+guard->drop*down+
                        down*(.75f*(1.f-s*s)+.56f*wave+lean*s*.86f);
                    const float edge=(k==0||k==cols||j==rows)?1.f:0.f;
                    const float gather=.5f+.5f*std::sin(s*17.f+down*1.7f+seed);
                    const float pull=sat(down*7.f);
                    const float rise=.16f+pull*(.54f+.23f*edge+gather*(.33f+.32f*down));
                    // Broad irregular hand-wipes on the clay worker's panel.
                    // On the fishmonger's guard use a darker damp centre.
                    const float stain=sat(1.f-std::abs(s-.19f+.15f*wave)*1.23f)*
                        sat(1.f-std::abs(down-.32f)*2.27f);
                    const float grain=noise(key+j*151u+k*137u);
                    const float dye=sat(.16f+.10f*grain+.42f*edge+
                        (fish?.55f:.15f)*stain+.12f*gather);
                    const float soil=sat(.12f+.08f*grain+down*down*.19f+
                        (fish?.06f:.53f)*stain*(.65f+.35f*grain));
                    const int id=pin(true,x,y,rise,dye,soil);
                    if(k&&j)quad(true,corner,above[k],id,prev,1);
                    corner=above[k];above[k]=id;prev=id;
                }
            }
        }
    }
};
