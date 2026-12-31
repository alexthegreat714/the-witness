#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

// In centimetres, in the animated body's translating and rotating frame.
// No dependency on scene objects. The motion test drives this very same solver.
namespace LakeFabric
{
    struct Vec
    {
        float x,y,z;
        Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
        Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
        Vec operator*(float f)const{return {x*f,y*f,z*f};}
        float dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
        float sq()const{return dot(*this);}
    };
    inline Vec clampLength(Vec d,float r)
    {
        const float q=d.sq();
        return q>r*r ? d*(r/std::sqrt(q)):d;
    }
    struct Pin {int vertex;float move,limit;};
    struct Link {int i,j;float rest,strength;};
    struct Capsule {Vec a,b;float r,s;};
    struct Segment
    {
        Vec a,dir;
        float inv,r,diff;
        void fit(Capsule c)
        {
            a=c.a;dir=c.b-c.a;inv=1.f/(dir.sq()+1.e-6f);r=c.r+.32f;diff=(c.s+.32f)-r;
        }
        void repel(Vec& p)const
        {
            Vec d=p-a;
            const float t=std::clamp(d.dot(dir)*inv,0.f,1.f);
            d=d-dir*t;
            const float radius=r+t*diff;
            const float q=d.sq();
            if(q<radius*radius&&q>1.e-10f)p=p+d*(radius/std::sqrt(q)-1.f);
        }
    };
    struct Panel {int a,b,c;};
    struct FoldContact
    {
        // Contacts are generated per garment, with node indices on the same
        // welded pattern as the live solver. No forces cross between actors.
        static constexpr float gap=.82f;
        bool enabled=false;
        unsigned contacts=0,pointPairs=0,crossings=0;
        float deepest=0;
        std::vector<Panel> faces;
        std::vector<unsigned long long> skip;
        std::vector<int> head,next;
        struct Candidate {int point;Panel face;};
        std::vector<Candidate> active;
        int words=0;

        void Enable(int n,const std::vector<Link>& links,const std::vector<Panel>& panels)
        {
            enabled=true;faces=panels;
            words=(n+63)/64;
            skip.assign(n*words,0);head.resize(16384);next.resize(n);
            auto join=[this](int a,int b)
            {
                skip[a*words+(b>>6)]|=1ull<<(b&63);
                skip[b*words+(a>>6)]|=1ull<<(a&63);
            };
            for(int i=0;i<n;++i)join(i,i);
            for(const Link& l:links)join(l.i,l.j);
            for(Panel f:faces){join(f.a,f.b);join(f.b,f.c);join(f.a,f.c);}
        }
        bool neighbor(int a,int b)const
        {
            return (skip[a*words+(b>>6)]>>(b&63))&1;
        }
        static Vec cross(Vec u,Vec v)
        {
            return {u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
        }
        static int cell(float v){return int(std::floor(v*.2f));}
        static int key(int a,int b,int c)
        {
            return int((unsigned(a)*73856093u^unsigned(b)*19349663u^unsigned(c)*83492791u)&16383u);
        }
        // Closest barycentric coordinates, including edges and corners. The
        // contact correction is shared by all four nodes in inverse mass ratio.
        static Vec nearest(Vec ab,Vec ac,Vec ap)
        {
            const float d1=ab.dot(ap),d2=ac.dot(ap);
            if(d1<=0&&d2<=0)return {1,0,0};
            const Vec bp=ap-ab;
            const float d3=ab.dot(bp),d4=ac.dot(bp);
            if(d3>=0&&d4<=d3)return {0,1,0};
            const float vc=d1*d4-d3*d2;
            if(vc<=0&&d1>=0&&d3<=0)
            {
                const float v=d1/(d1-d3+1.e-12f);return {1-v,v,0};
            }
            const Vec cp=ap-ac;
            const float d5=ab.dot(cp),d6=ac.dot(cp);
            if(d6>=0&&d5<=d6)return {0,0,1};
            const float vb=d5*d2-d1*d6;
            if(vb<=0&&d2>=0&&d6<=0)
            {
                const float v=d2/(d2-d6+1.e-12f);return {1-v,0,v};
            }
            const float va=d3*d6-d5*d4;
            if(va<=0&&d4>=d3&&d5>=d6)
            {
                const float v=(d4-d3)/((d4-d3)+(d5-d6)+1.e-12f);return {0,1-v,v};
            }
            const float k=1.f/(va+vb+vc+1.e-12f);return {va*k,vb*k,vc*k};
        }
        void Separate(int i,Panel f,std::vector<Vec>& x,const std::vector<Vec>& old,const std::vector<Pin>& pins,bool collect=true)
        {
            const int j=f.a,k=f.b,l=f.c;
            const Vec ab=x[k]-x[j],ac=x[l]-x[j],ap=x[i]-x[j];
            const Vec face=cross(ab,ac);
            const float len=face.sq();
            if(len<1.e-9f)return;
            const float side=ap.dot(face);
            const Vec priorA=old[i]-old[j],priorB=old[k]-old[j],priorC=old[l]-old[j];
            const Vec priorFace=cross(priorB,priorC);
            const float before=priorA.dot(priorFace);
            const bool flip=before*side<0&&priorFace.dot(face)>0;
            const float band=collect?gap+.25f:gap;
            if(!flip&&side*side>=band*band*len)return;
            Vec w=nearest(ab,ac,ap);
            Vec d=ap-ab*w.y-ac*w.z;
            float q=d.sq();
            bool through=false;
            if(flip)
            {
                // Recover the side from the last substep only for a path
                // that crossed inside the triangle. Sliding around a cuff
                // edge should be free to continue on the other side.
                const float u=before/(before-side);
                const Vec e=priorB+(ab-priorB)*u,h=priorC+(ac-priorC)*u,p=priorA+(ap-priorA)*u;
                const Vec hit=nearest(e,h,p);
                if(hit.x>0&&hit.y>0&&hit.z>0){through=true;w=hit;}
            }
            if(collect&&(through||q<band*band))active.push_back({i,f});
            if(!through&&q>=gap*gap)return;
            const float wi=pins[i].move,wj=pins[j].move*w.x,wk=pins[k].move*w.y,wl=pins[l].move*w.z;
            const float total=wi+wj*w.x+wk*w.y+wl*w.z;
            if(total<1.e-7f)return;
            const float distance=std::sqrt(q);
            Vec normal=face*((before<0?-1.f:1.f)/std::sqrt(len));
            if(!through&&distance>1.e-6f)normal=d*(1.f/distance);
            const float depth=through?gap+std::abs(side)/std::sqrt(len):gap-distance;
            Vec relative=(x[i]-old[i])-(x[j]-old[j])*w.x-(x[k]-old[k])*w.y-(x[l]-old[l])*w.z;
            Vec friction=collect?clampLength(relative-normal*relative.dot(normal),depth*.16f):Vec{0,0,0};
            Vec delta=(normal*depth-friction)*(1.f/total);
            x[i]=x[i]+delta*wi;
            x[j]=x[j]-delta*wj;x[k]=x[k]-delta*wk;x[l]=x[l]-delta*wl;
            ++contacts;if(through)++crossings;
            deepest=std::max(deepest,depth);
        }
        void Solve(std::vector<Vec>& x,const std::vector<Vec>& old,const std::vector<Pin>& pins)
        {
            if(!enabled||x.size()!=next.size())return;
            active.clear();
            std::fill(head.begin(),head.end(),-1);
            // Keep points in the grid, not thousands of duplicated face AABBs.
            // Bound the sweep by the biggest actual displacement this substep.
            float travel=0;
            for(int i=0;i<int(x.size());++i)
            {
                Vec p=x[i];
                travel=std::max(travel,(p-old[i]).sq());
                for(int a=cell(p.x-gap);a<=cell(p.x+gap);++a)
                for(int b=cell(p.y-gap);b<=cell(p.y+gap);++b)
                for(int c=cell(p.z-gap);c<=cell(p.z+gap);++c)
                for(int j=head[key(a,b,c)];j>=0;j=next[j])
                {
                    Vec d=x[i]-x[j];const float q=d.sq();
                    if(q>=gap*gap||neighbor(i,j))continue;
                    const float u=pins[i].move,v=pins[j].move;
                    if(u+v<1.e-7f)continue;
                    const float length=std::sqrt(q);
                    Vec axis=length>1.e-6f?d*(1.f/length):old[i]-old[j];
                    if(length<=1.e-6f)axis=axis.sq()>1.e-12f?axis*(1.f/std::sqrt(axis.sq())):Vec{0,0,1};
                    const Vec corr=axis*((gap-length)/(u+v));
                    x[i]=x[i]+corr*u;x[j]=x[j]-corr*v;
                    ++pointPairs;
                }
                const int h=key(cell(x[i].x),cell(x[i].y),cell(x[i].z));
                next[i]=head[h];head[h]=i;
            }
            const float pad=std::max(gap+.25f,std::min(7.f,std::sqrt(travel)))+.05f;
            for(Panel f:faces)
            {
                const Vec a=x[f.a],b=x[f.b],c=x[f.c];
                const Vec oa=old[f.a],ob=old[f.b],oc=old[f.c];
                const auto bounds=[pad](float x0,float x1,float x2,float x3,float x4,float x5)
                {
                    return std::min({x0,x1,x2,x3,x4,x5})-pad;
                };
                const Vec low={bounds(a.x,b.x,c.x,oa.x,ob.x,oc.x),bounds(a.y,b.y,c.y,oa.y,ob.y,oc.y),bounds(a.z,b.z,c.z,oa.z,ob.z,oc.z)};
                const Vec high={-bounds(-a.x,-b.x,-c.x,-oa.x,-ob.x,-oc.x),-bounds(-a.y,-b.y,-c.y,-oa.y,-ob.y,-oc.y),-bounds(-a.z,-b.z,-c.z,-oa.z,-ob.z,-oc.z)};
                for(int u=cell(low.x);u<=cell(high.x);++u)
                for(int v=cell(low.y);v<=cell(high.y);++v)
                for(int w=cell(low.z);w<=cell(high.z);++w)
                for(int i=head[key(u,v,w)];i>=0;i=next[i])
                {
                    Vec p=x[i];
                    if(p.x<low.x||p.x>high.x||p.y<low.y||p.y>high.y||p.z<low.z||p.z>high.z)continue;
                    if(neighbor(i,f.a)||neighbor(i,f.b)||neighbor(i,f.c))continue;
                    Separate(i,f,x,old,pins);
                }
            }
        }
    };
    struct Solver
    {
        FoldContact self;
        std::vector<Vec> x,speed,old,prior,guide;
        std::vector<Capsule> prevCaps;
        std::vector<Segment> bones;
        // Scratch belongs to this garment's worker, never to the shared pattern.
        // The mass and compliance terms are constant for all 3 * steps sweeps.
        struct Constraint { int i,j; float rest,stiffness,u,v; };
        std::vector<Constraint> constraints;
        // Retain velocity between animation frames. Interpolate the pin and
        // capsule path, so a fast reach at 24 Hz cannot tunnel in one large step.
        void Step(const std::vector<Pin>& pins,const std::vector<Link>& links,
            const std::vector<Vec>& target,const std::vector<Capsule>& caps,
            Vec gravity,Vec wind,float dt,bool reset)
        {
            const int n=int(pins.size());
            self.contacts=self.pointPairs=self.crossings=0;self.deepest=0;
            if(reset||x.size()!=pins.size()||prevCaps.size()!=caps.size()||dt>.125f||dt<0)
            {
                x=prior=target;speed.assign(n,Vec{0,0,0});
                old.resize(n);guide.resize(n);prevCaps=caps;bones.resize(caps.size());
                return;
            }
            if(dt<.00001f)return;
            const int steps=std::clamp(int(std::ceil(dt*120.f-.0001f)),1,15);
            const float h=dt/steps,damp=std::exp(-h*5.6f),inv=1.f/h;
            const float compliance=1.f/(14400.f*h*h);
            constraints.clear();
            constraints.reserve(links.size());
            for(const Link& l:links)
            {
                const float u=pins[l.i].move,v=pins[l.j].move;
                if(u+v<=0)continue;
                const float stiffness=l.strength/(l.strength+compliance*(1.f-l.strength));
                constraints.push_back({l.i,l.j,l.rest,stiffness,u,v});
            }
            // Inverse masses give the shoulders and belt infinite mass while
            // retaining stretch, shear and second-neighbor bending everywhere else.
            for(int k=1;k<=steps;++k)
            {
                const float a=float(k)/steps;
                for(size_t j=0;j<caps.size();++j)
                {
                    const Capsule& c=prevCaps[j];const Capsule& b=caps[j];
                    bones[j].fit({c.a+(b.a-c.a)*a,c.b+(b.b-c.b)*a,b.r,b.s});
                }
                for(int i=0;i<n;++i)
                {
                    const float w=pins[i].move;
                    const Vec g=prior[i]+(target[i]-prior[i])*a;
                    guide[i]=g;old[i]=x[i];
                    if(w==0){x[i]=g;continue;}
                    // Weak attachment to the underlying pose keeps the sewn
                    // outline. Gravity and momentum dominate toward the hem.
                    const Vec spring=(g-x[i])*(36.f+470.f*(1.f-w)*(1.f-w));
                    const float ripple=1.f+.28f*std::sin(.077f*g.z+.06f*g.x);
                    const Vec force=gravity+wind*(w*ripple)+spring;
                    x[i]=x[i]+speed[i]*(h*damp)+force*(h*h);
                }
                for(int iter=0;iter<3;++iter)
                {
                    for(const Constraint& l:constraints)
                    {
                        const Vec d=x[l.j]-x[l.i];
                        const float q=d.sq();
                        if(q<1.e-9f)continue;
                        const Vec corr=d*((1.f-l.rest/std::sqrt(q))*l.stiffness/(l.u+l.v));
                        x[l.i]=x[l.i]+corr*l.u;
                        x[l.j]=x[l.j]-corr*l.v;
                    }
                    for(int i=0;i<n;++i)
                    {
                        const Pin& p=pins[i];
                        if(!p.move)continue;
                        Vec& pt=x[i];
                        if(iter==2)
                        {
                            for(const Segment& b:bones)b.repel(pt);
                        }
                        pt=guide[i]+clampLength(pt-guide[i],p.limit);
                    }
                }
                self.Solve(x,old,pins);
                // If a second layer pushes back, relax only the local stack.
                // Clamp between sweeps so a tethered cuff transfers the
                // remaining displacement to the looser panel opposite it.
                if(self.enabled&&!self.active.empty())
                {
                    auto tether=[&](int j){x[j]=guide[j]+clampLength(x[j]-guide[j],pins[j].limit);};
                    for(int pass=0;pass<3;++pass)
                    {
                        const int count=int(self.active.size());
                        for(int aIndex=0;aIndex<count;++aIndex)
                        {
                            const auto& c=self.active[(pass&1)?aIndex:count-1-aIndex];
                            tether(c.point);tether(c.face.a);tether(c.face.b);tether(c.face.c);
                            self.Separate(c.point,c.face,x,old,pins,false);
                        }
                    }
                }
                for(int i=0;i<n;++i)
                {
                    if(self.enabled)x[i]=guide[i]+clampLength(x[i]-guide[i],pins[i].limit);
                    speed[i]=clampLength((x[i]-old[i])*inv,420.f);
                }
            }
            prior=target;prevCaps=caps;
        }
    };
}
