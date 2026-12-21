"""Exercise actual street errands and the market ride offline, with no UE process or save."""
from pathlib import Path
from tempfile import TemporaryDirectory
from test_banks import run_suite


def test_lane_motion():
    source = Path(__file__).resolve().parents[1] / 'Unreal/Source/Witness'

    def part(file, start, end):
        text = (source / (file + '.inl')).read_text(encoding='utf-8')
        offset = text.index(start)
        return text[offset:text.index(end, offset)]

    code = r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include "ResidentTurn.h"
#define TEXT(x) x
#define UE_LOG(...) ((void)0)
namespace FMath {
    int RandRange(int a,int){return a;}
    double Abs(double x){return std::abs(x);}
    double Sin(double x){return std::sin(x);}
    double Cos(double x){return std::cos(x);}
    double Atan2(double a,double b){return std::atan2(a,b);}
    double Sqrt(double x){return std::sqrt(x);}
    int FloorToInt(double x){return int(std::floor(x));}
    double Max(double x,double y){return std::max(x,y);}
    double Min(double x,double y){return std::min(x,y);}
    double Lerp(double x,double y,double a){return std::lerp(x,y,a);}
    double Clamp(double x,double a,double b){return std::clamp(x,a,b);}
    double UnwindRadians(double x){return std::remainder(x,6.28318530718);}
    double DegreesToRadians(double x){return x*.017453292519943295;}
    double RadiansToDegrees(double x){return x/.017453292519943295;}
}
struct FRandomStream {
    uint32_t State=0;
    void Initialize(int seed){State=seed;}
    float FRandRange(float a,float b){
        State=State*196314165u+907633515u;
        return a+(b-a)*float(State>>9)/8388608.f;
    }
    int RandRange(int a,int b){return int(FRandRange(float(a),float(b+1)));}
};
struct FVector {
    double X,Y,Z;
    static const FVector ZeroVector;
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
    FVector& operator+=(FVector p){return *this=*this+p;}
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
    double Dot(FVector p)const{return X*p.X+Y*p.Y+Z*p.Z;}
    double Size2D()const{return std::hypot(X,Y);}
    FVector GetSafeNormal()const{return Size2D()>1e-9?*this*(1./Size2D()):ZeroVector;}
    static double Dist2D(FVector a,FVector b){return (a-b).Size2D();}
};
const FVector FVector::ZeroVector={};
namespace Banks {
''' + part('BanksPlaces', 'struct FResident', 'static const TCHAR* const DebtResult') + r'''
}
struct Scene {
    struct {FVector Location{771,50,96};bool Journal=false;float Remaining=0;} Walk;
    struct {bool Working=false;} Counter;
    struct Voice {
        bool Playing=false;
        bool IsValid()const{return true;}
        bool IsPlaying()const{return Playing;}
        Voice* operator->(){return this;}
    } FisherSpeech;
    int LastSale=-1;
    float AnswerTime=0;
    std::string CurrentCue;
    struct {int Parts[1]{};} Merchants[4];
    enum class EPanel {Outside, Map, Again};
    EPanel Panel=EPanel::Outside;
    bool Talking=false,Test=true;
    bool InConversation()const{return Talking;}
''' + part('Errands', 'struct FVisit', '    FVisit Pier[') + r'''
    FVisit LaneWalk[14],Shopping[4];
    void Footfall(int,const FVisit&,int){}
''' + part('Errands', 'static double StreetHeight', 'bool InConversation') + \
        part('Errands', 'struct FWay', 'void TownErrand') + \
        part('Errands', 'void AfterSale', '\n    }\n') + r'''
    }
    FVector Step(int i,float dt){
        const auto& resident=Banks::People[i];
        auto v=FVector{resident.X,resident.Y,0};
        double yaw=resident.Heading;
        LocalErrand(i,dt,v,yaw);
        assert(std::isfinite(yaw));
        return v;
    }
};
int main(){
    for(int hz : {24,30,60,120}){
        const float dt=1.f/hz;
        Scene w;
        // Player rides straight from the hitch, pauses to look round, then
        // continues to the fish counter. The two workers cross independently.
        double closest=1e9;
        for(int n=0;n<22*hz;++n){
            const double t=double(n)/hz;
            w.Walk.Location.X=771.-std::clamp((t-4.)*380.,0.,1383.)-std::clamp((t-11.)*380.,0.,1845.);
            for(int i:{8,11,12,13}){
                auto p=w.Step(i,dt);
                closest=std::min(closest,FVector::Dist2D(p,w.Walk.Location));
                if(n==7*hz && i==11)assert(p.Y<0 && p.X<-900.);
            }
        }
        assert(closest>115.);
        assert(w.LaneWalk[11].Dwelling && w.LaneWalk[11].Position.Y<-160.);
        assert(w.LaneWalk[12].Position.X<-4600 && w.LaneWalk[12].Position.Y>0);
        assert(w.LaneWalk[8].Visit==1 && !w.LaneWalk[13].Visit);
        // No jumping to the next waypoint or restarting when the journal
        // closes. A nearby worker waits for the conversation to finish.
        Scene held;
        held.Walk.Location={-1600,200,96};
        held.Talking=true;
        for(int n=0;n<6*hz;++n)held.Step(11,dt);
        assert(!held.LaneWalk[11].Visit);
        held.Talking=false;
        for(int n=0;n<4*hz;++n)held.Step(11,dt);
        assert(held.LaneWalk[11].Visit==1);
        const auto start=held.LaneWalk[11].Position;
        held.Walk.Journal=true;
        for(int n=0;n<5*hz;++n)assert(FVector::Dist2D(start,held.Step(11,dt))==0.);
        held.Walk.Journal=false;
        auto prior=start;
        for(int n=0;n<125*hz;++n){
            auto p=held.Step(11,dt);
            assert(FVector::Dist2D(p,prior)<105.*dt+.001);
            prior=p;
        }
        assert(held.LaneWalk[11].Leg==-1 && held.LaneWalk[11].Visit==1);
        // A sale can advance to the next scene before the reply finishes.
        // Keep the original speaker at their mark for the whole take.
''' + part('MarketRuntime', 'FVector Feet[]=', 'const int Talker=') + r'''
        // The static awning on the house and the independent fish canopy
        // overlap. These are their six street-facing post centers in cm.
        constexpr FVector posts[]={{-2664.38,-232.24,0},{-3129.62,-232.24,0},
            {-2847,-69,0},{-2847,-179,0},{-3053,-69,0},{-3053,-179,0}};
        for(int i=0;i<4;++i){
            Scene sale;
            sale.LastSale=i+1;
            sale.FisherSpeech.Playing=true;
            auto f=Feet[i];
            for(auto post:posts)assert(FVector::Dist2D(f,post)>48.);
            double yaw=QueueYaw[i];
            sale.AfterSale(i,i+1,dt,f,yaw);
            for(int n=0;n<10*hz;++n)sale.AfterSale(i,i+2,dt,f,yaw);
            assert(FVector::Dist2D(f,Feet[i])==0 && !sale.Shopping[i].Visit);
            sale.FisherSpeech.Playing=false;
            for(int n=0;n<50*hz;++n){
                sale.AfterSale(i,i+2,dt,f,yaw);
                for(auto post:posts)assert(FVector::Dist2D(f,post)>31.);
            }
            assert(sale.Shopping[i].Finished && sale.Shopping[i].Visit==1);
            assert(FVector::Dist2D(f,Feet[i])>400.);
        }
        // Let all four background travelers finish a full round trip with
        // randomized dwell times. They can visit different stopping places.
        Scene district;
        for(int i:{8,11,12,13}){
            bool back=false;
            for(int n=0;n<185*hz;++n){
                auto p=district.Step(i,dt);
                const auto& v=district.LaneWalk[i];
                if(v.Visit && v.Leg==-1){
                    assert(FVector::Dist2D(p,v.Home)<.01);
                    back=true;
                    break;
                }
            }
            assert(back);
        }
        std::printf("%d Hz: 4 round trips, journal, 4 sales and crossing passed, nearest rider %.1f cm\n",hz,closest);
    }
    for(int i=0;i<100;++i){
        double x=-6540.+i*9300./160.,y=-5200.+83*10400./174.;
        assert(std::abs(Scene::LaneFloor(x,y)-Scene::StreetHeight(x,y))<1e-6);
    }
    assert(Scene::BakedGround({1678.,105.,0.})<-5.);
}
'''
    with TemporaryDirectory(prefix='witness-lane-') as tmp:
        (Path(tmp) / 'lane.cpp').write_text(code, encoding='utf-8')
        run_suite('lane', source_dir=tmp)


if __name__ == '__main__':
    test_lane_motion()
