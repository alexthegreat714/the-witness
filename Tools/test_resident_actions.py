"""CPU regression for arm articulation through the resident pose bake and UE phase driver."""
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from harbor_people import resident_arm
from test_banks import run_suite


def test_joint_lengths():
    def pose(style, sign, phase):
        shoulder = (0., sign*(16.8 if style == 2 else 18.3), 131.25)
        return [shoulder, *resident_arm(style, sign, shoulder, phase + style*1.71)]

    def modes(samples):
        t = np.arange(samples)*np.pi*2/samples
        return np.stack([np.ones_like(t), np.sin(t), np.cos(t), np.sin(2*t), np.cos(2*t)], axis=1)

    back = np.linalg.pinv(modes(10))
    peak = 0.
    for i in (0,1,2,4,5):
        for sign in (-1,1):
            frames = np.array([pose(i, sign, k*np.pi/5) for k in range(10)])
            # Use the actual two-harmonic compression in villagers.bake.
            rebuilt = (modes(480)@back@frames.reshape(10,9)).reshape(480,3,3)
            for bank in [frames, rebuilt]:
                lengths = np.linalg.norm(np.diff(bank, axis=1),axis=2)
                err = abs(lengths-[29.4,25.25]).max()
                if bank is frames:
                    assert err<1e-9
                peak = max(peak, err)
            assert rebuilt[:,2,2].min()<82
            assert np.hypot(rebuilt[:,2,0], rebuilt[:,2,1]).min()>23.
    print(f'Maximum limb length error in compressed motion {peak:.2f} cm',flush=True)
    assert peak<.9


def test_relaxed_hands():
    """Verify that curl and closing the spread are independent on both hands."""
    from villagers import handspace
    from rig_lab.hands import _bones, pose_fingers
    for sign in (-1,1):
        points,ids = handspace(sign)[:2]
        mesh = points[ids]
        bones = list(_bones(sign,points,ids))
        def span(amount):
            posed = pose_fingers(mesh,sign,False,False,2.79,points,ids,
                                 grip_override=(.33,.385,.425,.46,.51),relaxed=amount)
            assert np.isfinite(posed).all()
            tips = np.stack([posed[b[-1][2]].mean(0) for b in bones[:4]])
            assert np.linalg.norm(np.diff(tips,axis=0),axis=1).min()>1.4
            return np.linalg.norm(tips[0]-tips[-1])
        widths = np.array([span(t) for t in np.linspace(0.,1.,9)])
        assert (np.diff(widths)<0).all() and .65 < widths[0]-widths[-1] < 2.
        print(f'Hand {sign:+}   index to little fingertip {widths[0]:.2f} to {widths[-1]:.2f} cm')


def test_runtime():
    here = Path(__file__).parent
    source = (here.parent/'Unreal/Source/Witness/ResidentMotion.inl').read_text()
    motion = source[source.index('struct FResidentMotion'):source.index('static constexpr int PierCount')]
    fixture = (here/'test_lane_motion.py').read_text()
    prelude = fixture[fixture.index('#include <algorithm>'):fixture.index('struct FVector')]
    harness = prelude + r'''
constexpr double UE_DOUBLE_PI = 3.141592653589793;
namespace FMath {double Exp(double x){return std::exp(x);}}
''' + motion + r'''
int main(){
    for (int rate : {24,30,60,120}){
        double maxVelocity = 0;
        int idle=0,low=0,spoken=0,high=0;
        for(int id=0;id<55;++id){
            FResidentMotion m;
            const int model=id%7;
            m.Dice.Initialize(85211+id*719);
            m.Phase=m.Dice.FRandRange(-3.14f,3.14f);
            m.FootPhase=m.Drift=m.Phase;
            m.Pick(false,false);
            m.Elapsed=m.Dice.FRandRange(0.f,float(m.Length+m.Rest));
            double last=0.;
            for (int i=0;i<rate*55;++i){
                const double dt=1./rate, t=i*dt;
                bool talk=t>30. && t<42.;
                double move=FMath::Clamp(std::min((t-43.)*3.,(51.-t)*3.),0.,1.);
                m.Elapsed+=dt*(talk?1.15:.95)*(1.-.72*move);
                if(m.Elapsed>=m.Length+m.Rest || (talk && m.Elapsed>m.Length+1.2))m.Pick(false,talk);
                double a=m.ArmPhase(model,dt,move,.3,talk,false);
                assert(std::isfinite(a));
                if(i>0)maxVelocity=std::max(maxVelocity,std::abs(last-a)*rate);
                last=a;
                double lift=0.5+0.5*std::cos(a+.35+model*1.71);
                if(t<30.){++idle;low+=lift<.17;}
                if(talk){++spoken;high+=lift>.58;}
                if(t>44. && t<50.)assert(lift<.13);
            }
        }
        std::printf("%d Hz, low while quiet %.1f%%, raised during speech %.1f%%, max %.2f rad/s\n",rate,100.*low/idle,100.*high/spoken,maxVelocity);
        std::fflush(stdout);
        assert(low>.82*idle && high>.11*spoken && maxVelocity<7.2);
    }
}
'''
    with TemporaryDirectory() as folder:
        (Path(folder)/'action.cpp').write_text(harness)
        run_suite('action', folder)


if __name__=='__main__':
    test_joint_lengths()
    test_relaxed_hands()
    test_runtime()
