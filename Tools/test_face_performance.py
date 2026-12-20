from pathlib import Path
import sys,tempfile
sys.path.insert(0,str(Path(__file__).resolve().parent))
import test_banks as t
root=Path(__file__).resolve().parents[1]/'Unreal/Source/Witness'
p=(root/'Performance.inl').read_text()
m=(root/'MarketMotion.inl').read_text()
header=r'''
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <iostream>
#include <vector>
#include <random>
#include <cassert>
#include <cstring>
#define UE_ARRAY_COUNT(x) (int)std::size(x)
#define TEXT(x) x
#define UE_LOG(...) ((void)0)
#include <span>
#define MakeArrayView(...) std::span<const float>(__VA_ARGS__)
using TCHAR=char;
using int8=signed char;
namespace FCString { int Strcmp(const char* a,const char* b){return strcmp(a,b);} }
namespace FMath {
using std::exp;
auto Exp(auto x){return exp(x);}
auto Abs(auto x){return std::abs(x);}
auto Max(auto a,auto b){return std::max(a,b);}
auto Lerp(auto a,auto b,auto c){return std::lerp(a,b,c);}
auto Clamp(auto a,auto b,auto c){return std::clamp(a,b,c);}
}
struct FRandomStream{std::mt19937 g;
void Initialize(int t){g.seed(t);}
float FRand(){return FRandRange(0,1);}
float FRandRange(float a,float b){return std::uniform_real_distribution<float>(a,b)(g);}};
struct UStaticMeshComponent{float Slots[32]{};
void SetCustomPrimitiveDataFloatArray(int i,std::span<const float> a){
auto N=a.size();
assert(i+N<=32);
std::copy(a.begin(),a.end(),Slots+i);}};
template<typename T> struct TWeakObjectPtr{
T* Value=nullptr;T* operator->(){return Value;}bool IsValid(){return Value!=nullptr;}};
template<typename T> using TSharedPtr=TWeakObjectPtr<T>;
template<typename T> struct TArray:std::vector<T>{int Num()const{return int(this->size());}};
struct FString:std::string{using std::string::operator=;
bool StartsWith(const char* s){return starts_with(s);}};
namespace Acting{
#include "PerformanceFrames.inl"
}
namespace Shore{struct B{double Heading=0;}; B Bodies[7];}
namespace Banks{struct P{int Model=0;}; P People[30];}
struct TestScene{
bool Test=false;
FString CurrentCue;
struct F{bool Offshore(){return false;}}Fisher;
'''
test=r'''
};
int main(){
long count=0;
double rawAcceleration=0.,drivenAcceleration=0.;
int closed=0;
int varied=0, released=0;
for(int hz:{24,30,60,120}){
 for(int j=0;j<UE_ARRAY_COUNT(Acting::Takes);++j){
 auto& t=Acting::Takes[j];
 TestScene w;
 TestScene::FExpression f;
 UStaticMeshComponent part,iris,whiskers;whiskers.Slots[10]=11.f;f.BeardParts.push_back({&whiskers});
 f.Parts.push_back({&part});
 f.EyeParts.push_back({&iris});
 w.PlayingTake=j; w.CurrentCue=t.Key;
 const bool shop=w.CurrentCue.starts_with("Widow") || w.CurrentCue.starts_with("Salt") || w.CurrentCue=="Clerk";
 bool live=false;float peak=0,lids=0,asym=0;
 float shape=0,lead=0,release=0,prevLip=0;
 double lastRaw=0.,lastJaw=0.,lastRawStep=0.,lastJawStep=0.;
 for(int n=0;n<hz*(t.Start+(t.Count-1)/60.+4.);++n){
  w.DriveFace(f,2,t.Actor,double(n)/hz,1.f/hz,shop);
  auto a=part.Slots;
  for(int k=0;k<14;k++)assert(std::isfinite(a[k]));
  assert(a[4]>=0 && a[4]<=1 && std::abs(a[5])<=.16f && a[6]>=-.145f && a[6]<=.113f);
  assert(a[0]>=0.f && a[0]<=1.f && a[1]>=-.5f && a[1]<=1.00001f);
  assert(a[2]>=-.53f && a[2]<=.66f);
  assert(std::abs(a[13]-prevLip)<3.5f/hz);prevLip=a[13];
  if(f.Last==j){
   shape=std::max(shape,std::abs(a[2]-f.Smile));
   lead=std::max(lead,std::abs(a[13]-f.LipSide));
  }else if(f.ReleasedAt>=0.){
   release=std::max(release,-f.Articulation);
   if(double(n)/hz-f.ReleasedAt>.85)
      assert(std::abs(f.Articulation)+std::abs(f.CornerLead)<.0001f);
  }
  if(hz==60 && f.Last==j){
   double point=(double(n)/hz-t.Start)*60.;
   int idx=t.First+int(point);
   double raw=std::lerp(double(Acting::Samples[idx][0]),double(Acting::Samples[idx+1][0]),point-int(point))/120.;
   if(raw<.001){assert(a[0]<.0011f && std::abs(a[1])<=.2901f);++closed;}
   double dRaw=raw-lastRaw,dJaw=a[0]-lastJaw;
   rawAcceleration+=(dRaw-lastRawStep)*(dRaw-lastRawStep);
   drivenAcceleration+=(dJaw-lastJawStep)*(dJaw-lastJawStep);
   lastRaw=raw;lastJaw=a[0];lastRawStep=dRaw;lastJawStep=dJaw;
  }
  assert(std::abs(a[11])<=.28f && a[12]>=0 && a[12]<=.22f && std::abs(a[13])<=.17f);
  for(int k=4;k<7;k++)assert(iris.Slots[k]==a[k]);assert(iris.Slots[7]==1);
  assert(whiskers.Slots[10]==11.f);for(int k=0;k<3;k++)assert(a[k]==whiskers.Slots[k]);
  if(f.Last>=0)live=true;
  peak=std::max(peak,a[0]);lids=std::max(lids,a[4]);asym=std::max(asym,std::abs(a[11]));
  ++count;
 }
 assert(live && peak>.1f && lids>.65f && asym>.02f && f.Jaw<.0001f && f.Last<0);
 if(shape>.009f && lead>.004f)++varied;
 if(release>.033f)++released;
 }
}
std::cout<<varied<<" expressive take/rate pairs and "<<released<<" natural releases"<<std::endl;
assert(varied==4*UE_ARRAY_COUNT(Acting::Takes) && released==varied);
// Interrupt a recorded vowel and let the mouth coast to neutral.
for(int hz:{24,30,60,120}){
 TestScene cut;
 TestScene::FExpression mouth;
 UStaticMeshComponent part;mouth.Parts.push_back({&part});
 cut.PlayingTake=0;cut.CurrentCue=Acting::Takes[0].Key;
 auto role=Acting::Takes[0].Actor;
 int frame=0;
 while(mouth.Jaw<.26f && frame<2*hz){
  cut.DriveFace(mouth,6,role,double(frame)/hz,1.f/hz,false);++frame;
 }
 assert(mouth.Jaw>=.26f);
 cut.PlayingTake=-1;cut.CurrentCue="";
 for(int i=0;i<hz;++i){
  float before=mouth.Jaw;
  cut.DriveFace(mouth,6,role,double(frame+i)/hz,1.f/hz,false);
  assert(mouth.Jaw<=before && mouth.Jaw>0);
 }
 assert(mouth.Jaw<.00001f && std::abs(mouth.CornerLead)+std::abs(mouth.Articulation)<.00001f);
}
assert(closed>100 && drivenAcceleration<.73*rawAcceleration);
std::cout<<closed<<" complete closures retained, jaw RMS acceleration ratio "
         <<std::sqrt(drivenAcceleration/rawAcceleration)<<" at 60Hz\n";
// Irregular playback-percent packets arrive at lower frequency than the
// animation tick. Ignore stale and out-of-order data. Simulate a lost
// callback stream, then a second take with a fresh audio handle.
for(int hz:{24,60,120}){
 TestScene playback;
 TestScene::FExpression mouth;
 TestScene::FSync packet;
 UStaticMeshComponent part;mouth.Parts.push_back({&part});
 playback.Sync.Value=&packet;
 auto& t=Acting::Takes[0];
 playback.PlayingTake=0;playback.CurrentCue=t.Key;
 double previous=-1.;
 for(int n=0;n<=hz*2;++n){
  const double time=double(n)/hz;
  if(time<1. && n%(hz/12)==0)packet.Position=float(time+.052);
  if(n==hz)packet.Position=.01f;
  playback.DriveFace(mouth,6,t.Actor,time,1.f/hz,false);
  double clock=time+mouth.VoiceOffset;
  if(n)assert(clock-previous>=.819/hz && clock-previous<=1.181/hz);
  if(n==hz)assert(mouth.VoiceOffset>.049);
  previous=clock;
 }
 assert(std::abs(mouth.VoiceOffset)<.0001);
 playback.StartSpeech=2.;packet.Position=0.f;
 playback.DriveFace(mouth,6,t.Actor,2.,1.f/hz,false);
 assert(mouth.VoiceOffset==0. && mouth.LastPacket==0.);
}
TestScene w;
TestScene::FExpression f;
UStaticMeshComponent part;
f.Parts.push_back({&part});
w.CurrentCue="Scene25";w.PlayingTake=0;
while(w.CurrentCue!=Acting::Takes[w.PlayingTake].Key)w.PlayingTake++;
float react=0;
for(int n=0;n<300;++n){w.DriveFace(f,10,"Tamar",double(n)/60,1.f/60,false);react=std::max(react,f.Thought);assert(f.Jaw==0);}
assert(react>.7f);
std::cout<<count<<" frames across "<<UE_ARRAY_COUNT(Acting::Takes)<<" takes at 24/30/60/120Hz; listening, jaw, lid, corner, brow and iris checks passed\n";
}
'''
source=header+p[:p.index('    void BeginTake')]+m[m.index('    static double MarketEase'):m.index('    // Choose an action')]+p[p.index('    // Facial beats'):]+test
with tempfile.TemporaryDirectory(prefix='witness-face-') as folder:
    out=Path(folder)
    (out/'stage.cpp').write_text(source,encoding='utf-8')
    t.run_suite('stage', source_dir=out)
