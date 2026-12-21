"""Exercise the actual torso-space market targets without Unreal or user saves."""
from pathlib import Path
from tempfile import TemporaryDirectory

from test_banks import run_suite


def test_merchant_gestures():
    path = Path(__file__).resolve().parents[1] / 'Unreal/Source/Witness/MarketMotion.inl'
    motion = path.read_text()

    def cut(start, end):
        i = motion.index(start)
        return motion[i:motion.index(end, i)]

    code = r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
using uint8=unsigned char;
struct AStaticMeshActor {};
template<typename T> using TWeakObjectPtr=T*;
template<typename T> using TArray=std::vector<T>;
using std::swap;
#define Swap swap
struct FVector {
    double X,Y,Z;
    static const FVector ZeroVector;
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
    FVector operator/(double k)const{return *this*(1./k);}
    double Size2D()const{return std::hypot(X,Y);}
};
const FVector FVector::ZeroVector{};
struct FRandomStream {
    std::mt19937 g;
    void Initialize(int n){g.seed(n);}
    int RandRange(int a,int b){return std::uniform_int_distribution<int>(a,b)(g);}
    float FRandRange(float a,float b){return std::uniform_real_distribution<float>(a,b)(g);}
    float FRand(){return FRandRange(0.f,1.f);}
};
namespace FMath {
    auto Max(auto a,auto b){return std::max(a,b);}
    auto Clamp(auto a,auto b,auto c){return std::clamp(a,b,c);}
    auto Lerp(auto a,auto b,double u){return a+(b-a)*u;}
    auto Sin(double x){return std::sin(x);}
    auto Cos(double x){return std::cos(x);}
    auto Atan2(double y,double x){return std::atan2(y,x);}
    auto Abs(double x){return std::abs(x);}
    auto Exp(double x){return std::exp(x);}
    int RandRange(int a,int){return a;}
}
struct Scene {
    bool Test=true;
    struct {int Leg=-1;bool Finished=false;double Blend=0.;} Shopping[4];
    struct {
        int Last=-1;
        double Stress=0.,ReleasedAt=-1.,Attention=0.,SpeechAt=-1.,FollowThrough=0.;
    } Expression;
''' + cut('    struct FMarketTrack','    struct FStreetStep') + \
        cut('    static double MarketEase','    void MerchantPose') + r'''
    void Step(int N,int Gesture,double Sec,double StepDuration,bool Arrived,double Range) {
#include "MarketJoints.inl"
        auto& M=Merchants[N];
        const auto* J=MarketJoints[N];
        bool Cue=M.Action!=Gesture;
        if(Cue){M.Start=Sec;M.Action=Gesture;}
        const double Radians=3.14159265359/180.;
        M.Heading=1.72;
        bool Snap=Arrived;
''' + cut('        constexpr double Tempo[]','        const FVector EyeLine=') + r'''
        const FVector EyeLine(Range,80.,18.);
''' + cut('        const double Bearing=', '        double WalkLift=') + r'''
        assert(std::isfinite(Pitch+Look+Focus+Turn+ChestLean+Tilt+RollL+RollR));
        M.Palm[0].Follow(L,18.,StepDuration,Snap);
        M.Palm[1].Follow(R,18.,StepDuration,Snap);
        M.Digits[1].Follow(Fingers[1],26.,StepDuration,Snap);
    }
};
int main(){
    for(int Hz:{24,30,60,120}){
        Scene world;
        for(int N=0;N<5;N++){
            auto& M=world.Merchants[N];
            int scans=0, fixes=0;
            double reading=-1.,previous=-1.;
            for(int i=0;i<Hz*90;i++){
                int gesture=i/Hz<30?0:i/Hz/10-2;
                world.Step(N,gesture,double(i)/Hz,1./Hz,i==0,i<Hz/3?400.:130.);
                if(M.PassAt>=0. && previous!=M.PassAt){++fixes;previous=M.PassAt;}
                if(M.ReadAt>=0. && reading!=M.ReadAt){++scans;reading=M.ReadAt;}
                auto L=M.Palm[0].Value,R=M.Palm[1].Value;
                assert(std::isfinite(L.X+L.Y+L.Z+R.X+R.Y+R.Z));
                if(gesture && i%(10*Hz)==10*Hz-1){
                    bool left=N==4 && gesture==3;
                    bool right=gesture==4 || ((gesture==2 || gesture==6) && (N==1 || N==2));
                    assert(left?L.Z>100.:L.Z<83.);
                    assert(right?R.Z>100.:R.Z<83.);
                }
            }
            assert(fixes==1);
            assert(N==4?scans>=4:scans==0);
        }
        std::printf("%d Hz passed five traders, six gestures, prop support, ledger and one glance per approach\n",Hz);
    }
}
'''
    with TemporaryDirectory(prefix='witness-merchant-') as folder:
        (Path(folder)/'merchant.cpp').write_text(code,encoding='utf-8')
        run_suite('merchant',source_dir=folder)


if __name__=='__main__':
    test_merchant_gestures()
