"""Makes every sound of the lake world from nothing: python -B Tools/sound_kit.py [names]. Then run_shore.py sound_install.py.

Mono at 32 kHz into ArtSource/Sound. A name ending in _L loops; one ending in a digit is one of several of a kind.
"""
import sys,zlib,json
from math import tau
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy.signal import butter,sosfilt,lfilter,fftconvolve
from scipy.io import wavfile
OUT=Path(__file__).resolve().parents[1]/'ArtSource/Sound'
S=32000
KIT={}
def sound(loud=.09,loops=False,many=1):
    def keep(f):
        for i in range(many):KIT[f.__name__+(str(i+1) if many>1 else '')+('_L' if loops else '')]=(f,loud,loops)
        return f
    return keep
class Bench:
    """A length of tape, and a hand that never shakes the same way for two names."""
    def __init__(B,name):B.R=np.random.default_rng(zlib.crc32(name.encode()));B.r=B.R.uniform;B.loops=name.endswith('_L')
    def tape(B,sec):B.y=np.zeros(int(sec*S)+(S if B.loops else 0));return B.y
    def t(B,d):return np.arange(max(8,int(d*S)))/S
    def noise(B,n,lo,hi,k=2):
        a=sosfilt(butter(k,[lo,min(hi,S*.49)],btype='bandpass',fs=S,output='sos'),B.R.normal(size=n+2000))[2000:];return a/max(1e-6,a.std())
    def slow(B,n,every,lo=0.,hi=1.):
        k=max(4,int(n/S/every)+3);p=B.r(lo,hi,k);x=np.linspace(0,k-1.001,n);i=x.astype(int);u=x-i;u=u*u*(3-2*u);return p[i]*(1-u)+p[i+1]*u
    def put(B,at,s,v=1.):
        j=int(at*S);n=len(B.y)
        if B.loops:
            j%=n;m=min(n-j,len(s));B.y[j:j+m]+=v*s[:m]
            if m<len(s):B.y[:min(n,len(s)-m)]+=v*s[m:m+n]
        elif j<n:m=min(n-j,len(s));B.y[j:j+m]+=v*s[:m]
def bow(u):return np.maximum(0,np.sin(np.pi*u))
def ring(x,f,bw):
    p=np.exp(-np.pi*bw/S);return lfilter([1-p],[1,-2*p*np.cos(tau*f/S),p*p],x)
def low(x,f,k=2):return sosfilt(butter(k,f,btype='low',fs=S,output='sos'),x)
def high(x,f,k=2):return sosfilt(butter(k,f,btype='high',fs=S,output='sos'),x)
def room(B,y,sec=1.1,wet=.2,dark=2600):
    n=int(sec*S);h=low(B.R.normal(size=n),dark)*np.exp(-np.arange(n)/S*6.9/sec);h/=np.sqrt((h*h).sum());w=fftconvolve(y,h)
    if B.loops:w[:len(w)-len(y)]+=w[len(y):]
    return y+wet*w[:len(y)]
def hum(B,t,f,rough=0.):
    """The buzz of a throat at pitch f, a number or a curve."""
    ph=np.cumsum(np.broadcast_to(f,t.shape)*(1+rough*B.R.normal(size=len(t))))/S;u=ph%1;return np.where(u<.4,.5-.5*np.cos(np.pi*u/.4),np.maximum(0,np.cos(np.pi*(u-.4)/.32))*(u<.56))-.33
def mouth(x,fs,bs=(90,110,170),g=(1,.55,.28)):
    y=0
    for f,b,k in zip(fs,bs,g):y=y+k*ring(x,f,b)
    return y/max(1e-6,np.abs(y).max())

# ---- the land, by day and by night ----
@sound(.05,True)
def Wind(B):
    y=B.tape(30);n=len(y);a=B.slow(n,2.6)**1.6;y+=B.noise(n,90,420)*(.25+a);y+=B.noise(n,500,1500)*.32*a*a;y+=B.noise(n,1800,5200)*.10*a**3
@sound(.13,True)
def Gale(B):
    y=B.tape(24);n=len(y);a=B.slow(n,1.1,.25);y+=B.noise(n,60,300)*(.4+a);y+=B.noise(n,400,1300)*.55*a*a;w=B.slow(n,.7,380,760)
    y+=.35*a*np.sin(tau*np.cumsum(w)/S)*B.slow(n,.23)**2*.5;y+=B.noise(n,1500,6000)*.22*a
@sound(.10,True)
def Rain(B):
    y=B.tape(22);n=len(y);y+=B.noise(n,900,9000)*.5*(.8+.3*B.slow(n,1.7));y+=B.noise(n,150,700)*.3
    for _ in range(3600):
        t=B.t(.012);y0=np.sin(tau*B.r(1200,5200)*t)*np.exp(-t*B.r(300,900));B.put(B.r(0,22),y0,B.r(.2,1.4))
@sound(.05,True)
def Crickets(B):
    y=B.tape(26);n=len(y);y+=B.noise(n,120,420)*.05*(1+B.slow(n,3))
    for f,rate,gap,v in((4350,31,.92,.8),(4720,27,1.31,.5),(3980,35,.71,.32),(5150,24,1.83,.22)):
        at=B.r(0,1)
        while at<26:
            k=int(B.r(3,6))
            for i in range(k):
                t=B.t(.021);B.put(at+i/rate,np.sin(tau*f*(1+B.r(-.002,.002))*t)*bow(t/t[-1])**1.4,v*(.7+.3*i/k))
            at+=gap*B.r(.86,1.18)
    for _ in range(7):
        at=B.r(0,25);f=B.r(560,640)
        for i in range(2):
            t=B.t(.34);B.put(at+i*.62,np.sin(tau*f*t*(1-.05*t))*bow(t/t[-1])**2,.16)
@sound(.045,True)
def Day(B):
    y=B.tape(38);n=len(y);y+=B.noise(n,140,520)*.05*(1+2*B.slow(n,3));buzz=B.noise(n,4300,7000)*(.5+.5*np.sin(tau*np.arange(n)/S*86))**2;y+=buzz*.055*B.slow(n,4.4)**2
    at=.4
    while at<37:                                     # sparrows on the walls
        f=B.r(3100,4300)
        for _ in range(B.R.integers(1,6)):
            d=B.r(.045,.10);t=B.t(d);u=t/t[-1];p=tau*np.cumsum(f*(1+.34*np.sin(np.pi*u*B.r(.7,1.2))-.16*u))/S;B.put(at,(np.sin(p)+.18*np.sin(2*p))*bow(u)**1.2,B.r(.08,.34));at+=d+B.r(.05,.17)
        at+=B.r(.5,2.6)
    for at in(3.2,14.6,27.1):                        # a dove, three notes and a rest
        for k in range(3):
            for o,d,f in((0,.24,452),(.33,.52,505),(1.0,.36,440)):
                t=B.t(d);u=t/t[-1];p=tau*np.cumsum(f*(1+.03*np.sin(np.pi*u)+.012*np.sin(tau*22*t)))/S;B.put(at+1.72*k+o,(np.sin(p)+.12*np.sin(2*p))*bow(u)**.8,.17)
@sound(.07,True)
def Brook(B):
    y=B.tape(20);n=len(y);y+=B.noise(n,300,1400)*.25*(.8+.4*B.slow(n,.5));y+=B.noise(n,1400,6000)*.10
    for _ in range(5200):
        d=B.r(.02,.09);t=B.t(d);f=np.exp(B.r(np.log(380),np.log(2100)));B.put(B.r(0,20),np.sin(tau*f*(t+t*t*B.r(1,5)))*np.exp(-t*4.6/d)*(1-np.exp(-t*900)),B.r(.05,.5)*(700/f)**.4)
@sound(.06,True)
def Fire(B):
    y=B.tape(16);n=len(y);y+=B.noise(n,60,260)*.3*(.6+.7*B.slow(n,.35));y+=B.noise(n,500,2400)*.07*(.4+B.slow(n,.28))
    for _ in range(460):
        d=B.r(.004,.03);t=B.t(d);B.put(B.r(0,16)if B.r()<.4 else 16*B.r()**.5*B.r(.9,1.1)%16,B.noise(len(t),900,9000)*np.exp(-t*6/d),B.r(.05,1)**3*2.6)
VOWELS=((730,1090,2440),(530,1840,2480),(270,2290,3010),(570,840,2410),(300,870,2240),(660,1720,2410),(490,1350,1690))
def talk(B,sec,f0,quick=4.4):
    y=np.zeros(int(sec*S)+S);at=B.r(0,.4)
    while at<sec:
        for _ in range(B.R.integers(4,13)):
            d=B.r(.7,1.35)/quick;t=B.t(d);u=t/t[-1];f=f0*B.r(.88,1.18)*(1+B.r(-.10,.14)*u+.01*np.sin(tau*5.5*t));x=mouth(hum(B,t,f,.01)+.05*B.R.normal(size=len(t)),VOWELS[B.R.integers(len(VOWELS))]);x*=bow(np.minimum(1,u*1.02))**.6
            j=int(at*S);m=min(len(y)-j,len(x))
            if m>0:
                y[j:j+m]+=x[:m]*B.r(.5,1)
                if B.r()<.4:
                    c=B.noise(int(.03*S),1800,7500)*np.hanning(int(.03*S))*.10;q=min(len(y)-j,len(c));y[j:j+q]+=c[:q]
            at+=d*B.r(.86,1.05)
        at+=B.r(.4,2.6)
    return y
@sound(.06,True)
def Market(B):
    y=B.tape(34)
    for i in range(15):
        near=B.r(.25,1)**2;v=talk(B,33,B.r(92,150)if i%5<3 else B.r(170,245),B.r(3.6,5.4));B.put(B.r(0,33),low(v,900+3200*near),.2+near)
    for _ in range(5):                               # somebody calls his fish
        at=B.r(1,31);f=B.r(150,215)
        for k,(d,g) in enumerate(((.22,1),(.2,1.12),(.62,1.34),(.3,1))):
            t=B.t(d);u=t/t[-1];B.put(at,mouth(hum(B,t,f*g*(1-.06*u),.006),VOWELS[(k*3)%7])*bow(u)**.5,.75);at+=d*1.02
    for _ in range(26):t=B.t(.12);B.put(B.r(0,33),ring(B.noise(len(t),200,4000)*np.exp(-t*60),B.r(300,1900),120),B.r(1,4))
    y[:]=room(B,y,.9,.5,1700)

# ---- things done by hand ----
def grit(B,d,lo,hi,sharp):t=B.t(d);u=t/t[-1];return B.noise(len(t),lo,hi)*(1-np.exp(-t*sharp))*np.exp(-u*5)*(.45+.55*B.slow(len(t),.012))
@sound(.05,many=5)
def StepDirt(B):
    B.tape(.30);t=B.t(.1);B.put(0,np.sin(tau*np.cumsum(95-240*t)/S)*np.exp(-t*46),.55);B.put(.004,grit(B,.13,350,3600,600),.26);B.put(B.r(.07,.10),grit(B,.12,600,5200,240),.13)
@sound(.05,many=5)
def StepStone(B):
    B.tape(.30);t=B.t(.05);B.put(0,ring(B.noise(len(t),400,5000)*np.exp(-t*170),B.r(520,760),160),3.2);B.put(0,grit(B,.06,1500,7500,900),.22);B.put(B.r(.08,.11),grit(B,.10,900,6500,300),.15)
def plash(B,d,v,n):
    x=np.zeros(int((d+.2)*S));t=B.t(d);u=t/t[-1];x[:len(t)]+=v*B.noise(len(t),250,2600)*(1-np.exp(-t*70))*np.exp(-u*4.6)*.5;x[:len(t)]+=v*.22*B.noise(len(t),2400,9000)*(1-np.exp(-t*40))*np.exp(-u*3.4)
    for _ in range(n):
        t=B.t(.07);f=np.exp(B.r(np.log(300),np.log(1900)));s=np.sin(tau*f*(t+t*t*B.r(1,5)))*np.exp(-t*B.r(50,130))*(1-np.exp(-t*900));j=int(B.r(.02,d)*S);m=min(len(x)-j,len(s));x[j:j+m]+=s[:m]*B.r(.05,.42)*v
    return x
@sound(.07,many=4)
def StepWater(B):B.tape(.55);B.put(0,plash(B,.30,1,16))
@sound(.09,many=3)
def Oar(B):
    B.tape(1.5);t=B.t(.20);f=B.r(300,390);B.put(0,(np.sin(tau*f*t+5*np.sin(tau*21*t))*.4+B.noise(len(t),250,900)*.2)*bow(t/t[-1])**2,.34);B.put(.16,plash(B,.62,1,34));B.put(.95,plash(B,.28,.4,18))
@sound(.12)
def Splash(B):B.tape(1.9);t=B.t(.2);B.put(0,np.sin(tau*np.cumsum(120-300*t)/S)*np.exp(-t*22),.9);B.put(.02,plash(B,1.3,1.4,150))
@sound(.08)
def Net(B):B.tape(1.7);B.put(0,grit(B,.5,700,4200,8),.24);[B.put(.45+B.r(0,.22),plash(B,.16,B.r(.2,.6),5))for _ in range(20)]
@sound(.13,many=3)
def Blow(B):
    B.tape(.45);t=B.t(.24);B.put(0,np.sin(tau*np.cumsum(B.r(96,128)*np.exp(-t*7)+34)/S)*np.exp(-t*19),1);B.put(0,low(B.noise(len(t),90,1500)*np.exp(-t*48),1300),.8);B.put(.002,grit(B,.07,900,5200,1500),.24)
@sound(.11,many=3)
def Clack(B):
    B.tape(.4);t=B.t(.22)
    for f,b,v in((B.r(760,860),36,1),(B.r(1420,1560),52,.6),(B.r(2550,2900),90,.35)):B.put(0,np.sin(tau*f*t)*np.exp(-t*b),v*.5)
    B.put(0,grit(B,.03,1500,8000,3000),.5)
@sound(.05,many=3)
def Swish(B):
    B.tape(.4);t=B.t(.3);u=t/t[-1];x=B.noise(len(t),200,6000);y=np.zeros_like(x);c=0;z=0
    f=300+1500*bow(u)**2
    g=2*np.sin(np.pi*f/S)
    for i in range(len(x)):c+=g[i]*(x[i]-z-.5*c);z+=g[i]*c;y[i]=c
    B.put(0,y*bow(u)**2.2,.5)
@sound(.12)
def Fall(B):
    B.tape(.9);t=B.t(.35)
    for at,v,f in((0,1,82),(.13,.6,104),(.24,.35,90)):B.put(at,np.sin(tau*np.cumsum(f*np.exp(-t*5)+26)/S)*np.exp(-t*15)+.4*low(B.noise(len(t),80,900)*np.exp(-t*30),900),v)
    B.put(.02,grit(B,.6,500,4200,60),.22)
@sound(.08,many=2)
def Door(B):
    B.tape(1.7);t=B.t(1.05);u=t/t[-1];f=B.r(150,190)*(1+.5*u+.18*np.sin(tau*2.3*u));pl=(np.cumsum(f)/S)%1;x=np.exp(-pl*9)*(.6+.4*B.R.normal(size=len(t)));B.put(0,mouth(x,(430,980,2300),(60,90,160))*bow(u)**.7*(.5+.5*B.slow(len(t),.07)),.42)
    t=B.t(.25);B.put(1.12,np.sin(tau*92*t)*np.exp(-t*24)+.5*ring(B.noise(len(t),200,3000)*np.exp(-t*60),410,80)*5,.7)
@sound(.08)
def Latch(B):
    B.tape(.5)
    for at,v in((0,.6),(.13,1)):t=B.t(.1);B.put(at,sum(np.sin(tau*f*t)*np.exp(-t*b)for f,b in((1180,70),(2710,95),(4330,140)))+B.noise(len(t),900,7000)*np.exp(-t*240),v*.4)
@sound(.06,many=2)
def Coins(B):
    B.tape(.9)
    for i in range(5):
        at=.02+.085*i+B.r(0,.04);t=B.t(.34);f=B.r(2900,4100);B.put(at,sum(np.sin(tau*f*k*t+B.r(0,6))*np.exp(-t*b)*v for k,b,v in((1,17,1),(1.51,23,.7),(2.27,34,.45),(2.93,50,.3))),B.r(.3,.8)*np.exp(-i*.16))
@sound(.07)
def Take(B):B.tape(.5);B.put(0,grit(B,.32,300,2600,30),.3);t=B.t(.07);B.put(.2,np.sin(tau*150*t)*np.exp(-t*60),.5)
@sound(.08)
def Work(B):
    B.tape(.9)
    for at in(0,.31,.60):B.put(at+B.r(0,.03),grit(B,.24,400,3400,22),B.r(.2,.34))
@sound(.12)
def Shatter(B):
    B.tape(1.3);t=B.t(.12);B.put(0,B.noise(len(t),300,7000)*np.exp(-t*45),.9)
    for _ in range(46):t=B.t(.12);f=B.r(900,5200);B.put(.01+B.r(0,1)**2*.8,np.sin(tau*f*t)*np.exp(-t*B.r(50,130)),B.r(.05,.5))
@sound(.16,many=2)
def Thunder(B):
    y=B.tape(7);n=len(y);t=np.arange(n)/S;y+=low(B.noise(n,24,420),160)*np.exp(-t*.62)*(1-np.exp(-t*3))*(.3+B.slow(n,.33)**1.5)*1.2;B.put(.12,B.noise(int(.9*S),120,2400)*np.exp(-B.t(.9)*5.5)*(.3+B.slow(int(.9*S),.05)),.45)
@sound(.12)
def Quake(B):
    y=B.tape(6);n=len(y);t=np.arange(n)/S;u=t/6;y+=B.noise(n,18,90)*bow(u)**.7;y+=.35*B.noise(n,120,1100)*(.2+B.slow(n,.09)**2)*np.sin(np.pi*u)
@sound(.09)
def Whirl(B):y=B.tape(1.2);n=len(y);t=np.arange(n)/S;y+=B.noise(n,260,1300)*(.5-.5*np.cos(tau*(2.4*t+1.1*t*t)))**3*np.minimum(1,t*3)

# ---- the beasts ----
def cry(B,d,f,fs,shake=0.,rate=8.,rough=.02,air=.08,bw=(130,160,260)):
    t=B.t(d);u=t/t[-1];g=np.interp(u,np.linspace(0,1,len(f)),f)*(1+shake*.16*np.sin(tau*rate*t));x=mouth(hum(B,t,g,rough)+air*B.R.normal(size=len(t)),fs,bw,(1,.8,.45));return x*np.minimum(1,u*14)*np.minimum(1,(1-u)*7)*(1-shake*(.5+.5*np.sin(tau*rate*t)))
@sound(.07,many=3)
def Goat(B):B.tape(1.1);B.put(.02,cry(B,B.r(.5,.8),(B.r(380,430),B.r(430,500),B.r(330,390)),(880,1750,2900),.55,B.r(8.5,11)))
@sound(.07,many=2)
def Sheep(B):B.tape(1.3);B.put(.02,cry(B,B.r(.7,1.),(B.r(205,240),B.r(230,265),B.r(180,210)),(620,1450,2500),.42,B.r(6,7.5)))
@sound(.10)
def Donkey(B):
    B.tape(4.2);at=.05
    for i in range(4):B.put(at,cry(B,.42,(640,900,820),(1150,2300,3300),.1,30,.05,.35),.45+.1*i);B.put(at+.45,cry(B,.42,(190,240,170),(560,1250,2300),.3,26,.05,.22),.7+.08*i);at+=.93
@sound(.10,many=2)
def Dog(B):
    B.tape(.9);at=.02
    for i in range(2):B.put(at,cry(B,B.r(.13,.17),(B.r(300,360),B.r(430,520),B.r(220,270)),(720,1500,2700),0,8,.04,.3),1-.2*i);at+=B.r(.30,.42)
@sound(.08)
def Rooster(B):
    B.tape(2.6);at=.05
    for d,f in((.17,(560,760,740)),(.13,(720,840,800)),(.30,(800,1040,980)),(1.05,(940,1130,1060,820,540))):B.put(at,cry(B,d,f,(1050,2100,3400),.08,21,.012,.05));at+=d+.05
@sound(.12,many=2)
def Boar(B):
    B.tape(1.4);at=.02
    for _ in range(3):B.put(at,cry(B,B.r(.18,.34),(B.r(78,96),B.r(98,130),B.r(64,80)),(420,1050,2100),.35,B.r(24,34),.10,.45),B.r(.6,1));at+=B.r(.30,.46)
@sound(.11)
def Leopard(B):B.tape(2.4);B.put(.05,cry(B,2.0,(62,88,96,70,48),(380,880,1900),.55,19,.12,.6))
@sound(.06,many=3)
def Hoof(B):
    B.tape(.3);t=B.t(.09)
    for at,v in((0,1),(.085,.6)):B.put(at,ring(B.noise(len(t),150,3000)*np.exp(-t*110),B.r(330,470),90)*4+.3*np.sin(tau*110*t)*np.exp(-t*60),v)

# ---- music: a small lyre, a reed pipe and a hand drum ----
MODE=[0,1,4,5,7,8,10]                                # the old eastern mode, with its wide third step
def note(k,root=164.81):o,i=divmod(k,7);return root*2**(o+MODE[i]/12)
def pluck(B,f,d=2.6,v=1.,soft=.5):
    n=int(d*S);want=S/f;s=.62;N=int(want-(1-s));q=want-(1-s)-N;x=np.zeros(n);x[:N]=low(B.R.normal(size=N),900+5200*(1-soft)*v)*np.hanning(N)**.3;x[:N]-=np.roll(x[:N],int(N*.21))*.7
    a=np.zeros(N+3);a[0]=1;g=.9975**(110/f)**.0;g=1-.0032*(f/200)**.35
    for i,c in enumerate(np.convolve([1-q,q],[s,1-s])):a[N+i]-=g*c
    y=lfilter([1],a,x);y=y+.8*ring(y,235,40)+.5*ring(y,410,60);return v*y/max(1e-6,np.abs(y).max())*np.minimum(1,(n-np.arange(n))/(.12*S))
def pipe(B,f,d,v=1.,frm=None):
    t=B.t(d);u=t/t[-1];slide=1 if frm is None else 1+(frm/f-1)*np.exp(-t*26);vib=1+.0065*np.sin(tau*5.1*t)*np.clip((t-.22)*3,0,1);p=tau*np.cumsum(f*slide*vib)/S;env=np.minimum(1,t*13)*np.minimum(1,(t[-1]-t)*9)*(.86+.14*np.sin(tau*5.1*t+1))
    return v*env*(np.sin(p)+.34*np.sin(2*p)+.15*np.sin(3*p)+.05*np.sin(4*p)+.05*B.noise(len(t),f*.9,min(9000,f*6)))
def dum(B,v=1.):t=B.t(.7);return v*(np.sin(tau*np.cumsum(66+34*np.exp(-t*34))/S)*np.exp(-t*7.5)+.18*low(B.noise(len(t),80,1200)*np.exp(-t*50),1000))
def tek(B,v=1.):t=B.t(.16);return v*(.5*ring(B.noise(len(t),300,5000)*np.exp(-t*85),620,150)*5+.10*B.noise(len(t),2500,9000)*np.exp(-t*70))
def drone(B,sec,f,v):n=len(B.y);t=np.arange(n)/S;return v*sum(np.sin(tau*f*k*t+B.r(0,6))*a*(.7+.3*B.slow(n,3.1))for k,a in((1,1),(2.003,.35),(3.002,.2),(1.498,.4)))
def tune(B,line,at,beat,who=pluck,up=0,v=.6,**k):
    last=None
    for deg,b in line:
        if deg is not None:
            f=note(deg+up)
            if who is pluck:B.put(at+B.r(-.012,.012),pluck(B,f,min(3.4,b*beat+1.6),v*B.r(.8,1.05),**k))
            else:B.put(at,pipe(B,f,b*beat*.97,v*B.r(.9,1.05),last));last=f
        at+=b*beat
    return at
A1=[(0,1),(1,1),(2,1),(3,1),(4,2),(3,1),(2,1),(1,2),(0,2)];A2=[(4,1),(5,1),(4,1),(3,1),(2,1),(3,1),(1,2),(0,3),(None,1)]
B1=[(7,1.5),(6,.5),(5,1),(4,1),(5,1),(4,1),(3,2),(2,1),(3,1),(1,2),(0,2),(None,2)];B2=[(4,1),(4,.5),(5,.5),(6,1),(5,1),(4,2),(3,.5),(2,.5),(1,1),(2,2),(0,3),(None,1)]
@sound(.075,True)
def Title(B):
    y=B.tape(76);y+=drone(B,76,note(0)/2,.045);b=.62;at=1.
    for i in range(29):
        for j,k in enumerate((0,4,7,4)):B.put(1+i*4*b+j*b+B.r(-.01,.01),pluck(B,note(k+(3 if i%8 in(4,5)else 0))/2,2.4,B.r(.16,.24),.8))
    at=tune(B,A1+A2,at+4*b,b,v=.62);at=tune(B,B1,at,b,pipe,0,.30);at=tune(B,A1,at,b,v=.5);at=tune(B,B2,at,b,pipe,7,.17)
    tune(B,A2,at,b,v=.55);y[:]=room(B,y,2.4,.34,2400)
@sound(.06,True)
def Sneak(B):
    y=B.tape(32);y+=drone(B,32,note(0)/4,.11);b=.8
    for i in range(40):
        if i%4==0:B.put(i*b,dum(B,.5))
        if i%4==1 and i%8<4:B.put(i*b+.5*b,dum(B,.2))
        if B.r()<.18:B.put(i*b+.25*b,tek(B,.12))
    for at,k in((3,0),(4.6,1),(11,3),(12.2,2),(13.4,1),(19.6,0),(21.2,1),(22,0),(27,4),(28.4,3)):B.put(at,pluck(B,note(k)/2,3,.34,.8))
    y[:]=room(B,y,2.,.4,1500)
@sound(.10,True)
def Fight(B):
    y=B.tape(19.2);y+=drone(B,19.2,note(0)/4,.08);b=.30
    for i in range(64):
        k=i%8
        if k in(0,3,6):B.put(i*b,dum(B,.95 if k==0 else .7))
        if k in(1,2,4,5,7):B.put(i*b,tek(B,.55 if k in(2,5)else .28))
        if i%2==0:B.put(i*b,pluck(B,note((0,0,1,0,3,1,0,1)[i//2%8])/2,.9,.42,.3))
    for at,k in((9.6,4),(10.2,5),(10.8,4),(12,3),(13.2,1),(14.4,2),(15.6,1),(16.8,0)):B.put(at,pipe(B,note(k),.62,.20))
    y[:]=room(B,y,1.,.22,2600)
@sound(.06)
def Calm(B):
    y=B.tape(52);b=.74;at=tune(B,A1,.4,b,v=.5);at=tune(B,B1,at+b,b,pipe,0,.22);at=tune(B,A2,at+b,b,v=.46);tune(B,[(0,1),(2,1),(4,1),(7,4)],at,b,v=.4)
    for i in range(16):B.put(.4+i*4*b,pluck(B,note(0 if i%4<3 else 3)/2,3.,.22,.85))
    y[:]=room(B,y,2.2,.34,2300)
@sound(.06)
def Evening(B):
    y=B.tape(46);b=.86;at=tune(B,[(4,2),(3,1),(2,1),(3,2),(1,2),(2,1),(1,1),(0,4)],.5,b,pipe,0,.24);at=tune(B,[(0,1),(2,1),(4,1),(5,1),(4,2),(2,2),(1,2),(0,3)],at+b,b,v=.44);tune(B,[(7,2),(6,1),(5,1),(4,3),(1,1),(0,5)],at+b,b,pipe,0,.2)
    for i in range(13):B.put(.5+i*4*b,pluck(B,note((0,3,1,0)[i%4])/2,3.2,.2,.9))
    y[:]=room(B,y,2.4,.4,2100)
@sound(.065)
def Sorrow(B):
    y=B.tape(30);y+=drone(B,30,note(0)/2,.05)*np.sin(np.pi*np.arange(len(y))/len(y));b=1.05;tune(B,[(4,2),(5,1),(4,1),(3,2),(2,1),(1,3),(None,1),(2,1),(3,1),(1,2),(0,5)],1.2,b,pipe,0,.3)
    for i,k in enumerate((0,3,1,0,3,1,0)):B.put(1.2+i*3.6,pluck(B,note(k)/2,3.4,.3,.9))
    y[:]=room(B,y,2.8,.45,1900)
@sound(.075)
def Done(B):y=B.tape(9);tune(B,[(0,.5),(2,.5),(4,.5),(5,.5),(4,1),(7,4)],.1,.52,v=.6);[B.put(2.7+.05*i,pluck(B,note(k)/2,4,.4,.7))for i,k in enumerate((0,4,7,9))];B.put(2.7,dum(B,.4));y[:]=room(B,y,2.4,.4,2400)
@sound(.06)
def Clue(B):y=B.tape(2.6);[B.put(.02+.13*i,pluck(B,note(k),2.2,.5,.6))for i,k in enumerate((4,5,7))];y[:]=room(B,y,1.6,.35,2600)
@sound(.03)
def Pick(B):B.tape(.35);B.put(0,pluck(B,note(7),.3,.5,.75))
def make(name):
    f,loud,loops=KIT[name];B=Bench(name);f(B);y=B.y-B.y.mean()
    if loops:
        u=np.linspace(0,np.pi/2,S);y[:S]=np.cos(u)*y[-S:]+np.sin(u)*y[:S];y=y[:-S]
    else:y*=np.minimum(1,np.arange(len(y))/40)*np.minimum(1,(len(y)-np.arange(len(y)))/(.02*S))
    # As loud as asked over its own loudest third of a second, and never clipped.
    k=min(len(y),int(.33*S));c=np.cumsum(np.concatenate(([0],y*y)));e=(c[k:]-c[:-k])[::64]/k;r=np.sqrt(np.percentile(e,90)if loops else e.max());y*=min(loud*1.6/r,.93/np.abs(y).max())
    assert np.isfinite(y).all();wavfile.write(OUT/(name+'.wav'),S,np.int16(32767*y))
    p=np.abs(np.fft.rfft(y*np.hanning(len(y))))**2;fr=np.fft.rfftfreq(len(y),1/S);return name,round(len(y)/S,2),round(float(np.sqrt((y*y).mean())),4),round(float(np.abs(y).max()),2),int((p*fr).sum()/p.sum()),round(float(abs(y[0]-y[-1])),3)
if __name__=='__main__':
    names=[a for a in sys.argv[1:]]or list(KIT)
    with ProcessPoolExecutor(4)as X:rows=list(X.map(make,names))
    for r in rows:print('%-12s %6.2f s  rms %.4f  peak %.2f  centre %5d Hz  seam %.3f'%r)
    json.dump({n:[KIT[n][2]]for n in KIT},open(OUT/'kit.json','w'),indent=0)
