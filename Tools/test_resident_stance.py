"""CPU playthrough of the resident posture, stall work and approach sequence."""
from pathlib import Path
from tempfile import TemporaryDirectory
from test_banks import run_suite


def test_stance():
    here = Path(__file__).resolve().parent
    src = (here.parent / 'Unreal/Source/Witness/ResidentMotion.inl').read_text()
    fixture = (here / 'test_lane_motion.py').read_text()
    header = fixture[fixture.index('#include <algorithm>'):fixture.index('struct FVector')]
    # Exercise the same pose driver as the renderer, skipping the parcel scene
    # component and the upload to UE. All pose math and CPD layout are real.
    assert 'SetCustomPrimitiveDataFloatArray(17,MakeArrayView(Values))' in src
    code = header + r'''
constexpr double UE_DOUBLE_PI = 3.141592653589793;
namespace FMath { double Exp(double t){return std::exp(t);} }
struct FVector { double X, Y, Z; };
struct FCustomPrimitiveData { static constexpr int NumCustomPrimitiveDataFloats=36; };
namespace Shore { struct Body { double Heading; }; const Body Bodies[7]={}; }
#define UE_ARRAY_COUNT(X) (sizeof(X)/sizeof(*X))
struct Scene {
    static constexpr int PierCount=7, LaneCount=32;
    bool Test=true;
    struct Visit {double Travel;double Cycle()const{return Travel;}} LaneWalk[LaneCount]{};
    template<typename T> void StreetPose(int,int,float,T&){}
''' + src[src.index('struct FResidentMotion'):src.index('static constexpr int PierCount')] + r'''
    FResidentMotion Moves[60];
''' + src[src.index('template<typename TParts>'):src.index('if(Parcel && BakeryParcel')] + (
        src[src.index('const double X=FMath::Cos(H)'):src.index('int Applied=0;')]) + r'''
        (void)Parts;
        (void)Ambient;
        static_assert(UE_ARRAY_COUNT(Values)==19);
        for(auto x:Values)assert(std::isfinite(x));
        for(auto x:Look)assert(std::isfinite(x));
        assert(std::abs(Values[15]-M.LeanFore)<1.e-5 && std::abs(Values[16]-M.ShiftSide)<1.e-5);
        assert(std::abs(Values[17]-M.RibTurn)<1.e-6 && std::abs(Values[18]-M.RibRoll)<1.e-6);
    }
};
int main() {
    for(int hz:{24,30,60,120}){
        Scene scene;
        for(int id=0;id<52;++id){
            int model=id==18?1:id%7;
            auto& m=scene.Moves[id];
            double low=10.,high=-10.,maxIncline=0.,arm=0.;
            int goods=0;
            for(int frame=0;frame<hz*84;++frame){
                const double t=frame/double(hz),dt=1./hz;
                const double approach=t>32 && t<34?1.:0.;
                const double old=m.ShiftSide;
                scene.PerformResident(0,id,model,t,float(dt),t>80?1.:0.,t>68 && t<75,.16f,
                                      false,-1,-1,0.f,approach,.38,-.19);
                assert(std::abs(m.ShiftSide)<6. && std::abs(m.LeanFore)<9.);
                assert(std::abs(m.RibTurn)<.42 && std::abs(m.RibRoll)<.11);
                assert(std::abs(m.EyeX)<.156 && std::abs(m.EyeY)<.141);
                if(t>1 && t<79)assert(std::abs(m.ShiftSide-old)<16.*dt);
                if(t>33.6 && t<34.){
                    assert(std::abs(m.Glance+m.RibTurn-.38)<.01);
                    assert(std::abs(m.Dip+.19)<.01);
                    assert(m.Listen>.9 && m.Welcome<.1 && m.Recognition<.05);
                }
                if(t>32.19 && t<32.25)assert(m.Recognition>.6);
                if(t>32.54 && t<32.65)assert(m.Welcome>.8);
                if(t>81 || id==18){
                    assert(std::abs(m.LeanFore)+std::abs(m.ShiftSide)<.001);
                    assert(std::abs(m.RibTurn)+std::abs(m.RibRoll)<.001);
                }
                if(id!=2)assert(m.Inspect==0. && m.Goods==-1);
                if(id==2 && m.Inspect>.8 && m.Goods>=0)goods|=(1<<m.Goods);
                if(t<67){
                    low=std::min(low,m.ShiftSide);high=std::max(high,m.ShiftSide);
                    maxIncline=std::max(maxIncline,m.LeanFore);arm=std::max(arm,m.LiftArc);
                }
            }
            if(id!=18 && model!=3 && model!=6)assert(high-low>3.);
            if(id==2)assert(goods==7 && maxIncline>4. && arm>1.8);
        }
        // Same gaze blend as an arriving player, but the seller is looking
        // down at the tray. No greeting, even as her head and shoulders dip.
        Scene counter;
        for(int frame=0;frame<3*hz;++frame){
            counter.PerformResident(0,2,2,frame/double(hz),float(1./hz),0.,false,0,false,
                                    -1,-1,0.f,1.,.071,.396);
            auto& m=counter.Moves[2];
            assert(!m.Greeted && m.Recognition==0. && m.Welcome==0.);
            if(frame>hz)assert(m.Inspect>.8);
        }
        std::printf("%d Hz passed 52 residents, stall goods, upper body settling, visitor, parcel and gait\n",hz);
    }
}
'''
    with TemporaryDirectory(prefix="resident-stance-") as temp:
        (Path(temp) / 'stance.cpp').write_text(code)
        run_suite('stance', source_dir=temp)


if __name__ == '__main__':
    test_stance()
