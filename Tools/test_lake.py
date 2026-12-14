"""Fast numerical checks independent of rendering. Run lake_verify.py for the actual game."""
import math
from pathlib import Path
import lake_waves as waves

def elevation(x,y,t):
    h=sum(a*math.sin(kx*x+ky*y-t*freq+phase)
          for a,kx,ky,freq,phase in waves.spectrum())
    edge=1836+68*math.sin(y*.005)+43*math.sin(y*.012)
    s=max(0,min(1,(x-edge+90)/970))
    return -32+h*(.22+.78*s*s*(3-2*s))

def check_oars():
    # At each point in the drive and recovery the arm must reach the handle
    # without separating the hand or switching IK branches.
    a=math.dist((-6,18,77),(-5,27,49))
    b=math.dist((-5,27,49),(-38,19,47))
    heights=[]
    for frame in range(360):
        t=frame*math.pi/180
        dip=math.radians(12+7.5*math.cos(t))
        yaw=.341*math.sin(t)
        hand=(-38+57*math.sin(yaw)*math.cos(dip),76-57*math.cos(yaw)*math.cos(dip),47+57*math.sin(dip))
        d=math.dist(hand,(-6,18,77))
        assert abs(a-b)<d<a+b
        heights.append(47-198*math.sin(dip))
    assert min(heights)<-15 and max(heights)>20
    print('Oar blade centreline range (cm)',round(min(heights),1),round(max(heights),1))
    
if __name__=='__main__':
    assert waves.header()==(Path(__file__).resolve().parents[1]/'Unreal/Source/Witness/Waves.inl').read_text()
    for a,x,y,omega,phase in waves.spectrum():
        assert abs(omega**2-981*math.hypot(x,y))<1.e-8
    print('Gravity wave dispersion OK')
    for x in [1770,2360,3500,5700,10000]:
        series=[elevation(x,0,t/24) for t in range(1440)]
        assert max(series)<-15 and min(series)>-49
        assert max(series)-min(series)>4
    print('Nearshore and offshore wave range OK')
    check_oars()
