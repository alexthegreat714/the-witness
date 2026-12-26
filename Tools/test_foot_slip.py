"""Walk the real street errands offline and measure how far a planted sandal slides."""
from pathlib import Path
import re
import test_lane_motion as lane

MAIN = r'''
int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    double limit=0;
    for(int hz : {24,30,60,120}){
        const float dt=1.f/hz;
        for(int i:{8,11,12,13}){
            Scene w;
            w.Walk.Location={9000,9000,96};
            FVector prior[2]{};bool down[2]{};
            double slid=0,worst=0,walked=0,corner=0,pivot=0,rest=0;int steps=0;bool lead=true;
            for(int n=0;n<185*hz;++n){
                const auto before=w.LaneWalk[i].Position;
                const double yaw0=w.LaneWalk[i].Heading;
                w.Step(i,dt);
                const auto& v=w.LaneWalk[i];
                if(!n)continue;
                const double moved=FVector::Dist2D(before,v.Position);
                walked+=moved;
                // A sandal counts from the frame after it lands.
                const bool landing=v.Right!=lead;
                if(landing){lead=v.Right;++steps;}
                double swing,air[2];
                v.Soles(7.,swing,air[0],air[1]);
                const auto root=v.Position+Scene::PlantOffset(v,v.Heading)*v.Size;
                const double c=std::cos(v.Heading),s=std::sin(v.Heading);
                const bool turn=std::abs(FMath::UnwindRadians(v.Heading-yaw0))>.02*dt;
                for(int f=0;f<2;++f){
                    const double side=f?1.:-1.,x=v.Size*side*(7.+swing),y=v.Size*side*12.;
                    const FVector sole=root+FVector{c*x-s*y,s*x+c*y,0};
                    const bool planted=air[f]<.05;
                    if(planted && down[f] && n>1){
                        const double d=FVector::Dist2D(sole,prior[f]);
                        // Two sandals on the ground cannot both hold while the body moves.
                        // Count the one that carries the weight.
                        if(f==int(v.Right) && !landing){
                            if(!turn){slid+=d;worst=std::max(worst,d);}
                            else if(v.Blend>.2)corner+=d;
                            else pivot+=d;
                        }
                    }
                    down[f]=planted;prior[f]=sole;
                }
                if(v.Speed==0. && v.Air==0.)rest=std::max(rest,std::abs(v.Reach));
            }
            std::printf("%3d Hz resident %2d: walked %6.0f cm, %3d steps, slid %.2f cm straight, %.1f cm in corners, %.1f cm turning on the spot, worst frame %.3f, widest rest %.1f\n",
                hz,i,walked,steps,slid,corner,pivot,worst,rest);
            limit=std::max(limit,(slid+corner)/walked);
        }
    }
    std::printf("planted slide, corners included, is at most %.3f%% of the distance walked\n",100*limit);
    assert(limit<.04);
}
'''


def test_foot_slip():
    text = Path(lane.__file__).read_text(encoding='utf-8')
    start = text.index('int main(){')
    end = text.index("'''\n    with TemporaryDirectory")
    text = text[:start] + MAIN + text[end:]
    text = text.replace("    FVisit LaneWalk[14],Shopping[4];",
                        "''' + part('Errands', 'static FVector PlantOffset', '    // Which pose slots') + r'''\n    FVisit LaneWalk[14],Shopping[4];")
    text = re.sub(r"\n\nif __name__.*", "\n", text, flags=re.S).replace('witness-lane-', 'witness-slip-')
    space = {'__file__': lane.__file__, '__name__': 'slip'}
    exec(compile(text, 'foot_slip', 'exec'), space)
    space['test_lane_motion']()


if __name__ == '__main__':
    test_foot_slip()
