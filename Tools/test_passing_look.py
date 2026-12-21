"""Check actual Unreal approach behavior using the local C++ harness."""
from pathlib import Path
from tempfile import TemporaryDirectory
from test_banks import run_suite


def test_passing_look():
    cpp = r'''
#include <cassert>
#include <cmath>
#include <algorithm>
#include <cstdio>
namespace FMath {
double UnwindRadians(double t){return std::remainder(t,6.28318530718);}
double Atan2(double y,double x){return std::atan2(y,x);}
double Abs(double t){return std::abs(t);}
double Sqrt(double t){return std::sqrt(t);}
double Min(double a,double b){return std::min(a,b);}
double Clamp(double t,double a,double b){return std::clamp(t,a,b);}
}
constexpr int PierCount=7,LaneCount=32;
#include "PassingLook.inl"
int main(){
 for(int fps:{24,30,60,120}){
  for(int id=0;id<PierCount+LaneCount;++id){
   FPassingLook L;
   int starts=0;
   for(int f=0;f<fps*21;f++){
    const double s=f/double(fps);
    const double dist=s<1?-200:s<2?220:s<3?620:s<16?190:s<18?750:300;
    const double prev=L.Weight;
    L.Update(id,s,dist,100.,0.,-45.,true,s>=.5);
    assert(L.Weight>=0. && L.Weight<=1.);
    if(s<1 || (s>3 && s<=18))assert(L.Weight==0.);
    if(L.Weight>0. && !prev)++starts;
    if(L.Weight>0.)assert(L.Pitch<0 && L.Yaw>0 && L.Yaw<=.57 && L.Pitch>=-.23);
   }
   assert(starts==2);
   for(int f=0;f<4*fps;f++){
    L.Update(id,21+f/double(fps),200,60,0.,-40.,true,false);
    assert(!L.Weight);
   }
  }
  printf("PASS %d Hz, 39 observers, rear approach ignored, rider acknowledged, no repeated stare, cooldown, conversation priority\n",fps);
 }
}
'''
    with TemporaryDirectory(prefix='witness-observer-') as tmp:
        (Path(tmp)/'observer.cpp').write_text(cpp)
        run_suite('observer',source_dir=tmp)


if __name__=='__main__':
    test_passing_look()
