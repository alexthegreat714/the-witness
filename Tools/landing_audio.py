"""Original mono sources for four spatial emitters along the landing path."""
from pathlib import Path
from math import tau
root=Path(__file__).resolve().parents[1]/'ArtSource'/'LandingAudio'
rate=32000
# Centimetres. The final columns give near field radius, falloff and level.
sources={
    'Foreshore':(2110,-190,-2,375,2360,.44),
    'Hullwash':(2170,698,-6,255,1640,.39),
    'Olive':(805,-475,314,295,1620,.38),
    'Reeds':(1201,668,97,440,2390,.36)
}
bank_sources = {
    'LaneBirds': ('Olive', -2420,632,279,445,2380,.22),
    'Caravan': ('Reeds', -5180,-561,180,448,2040,.24),
    'Ford': ('Foreshore', -16960,-463,12,540,3810,.41),
    'Waterbirds': ('Reeds', -15720,969,90,337,3160,.33),
    'JordanTree': ('Olive', -15140,-951,318,350,3060,.28),
}
def make(key,sec,seed):
    import numpy as np
    from scipy.signal import butter,sosfilt
    from scipy.io import wavfile
    from scipy.ndimage import gaussian_filter1d
    R=np.random.default_rng(seed)
    r=R.uniform
    n=sec*rate
    y=np.zeros(n,dtype='f')
    def time(d):return np.arange(round(d*rate))/rate
    def band(count,lo,hi):
        a=sosfilt(butter(3,[lo,hi],btype='bandpass',fs=rate,output='sos'),R.normal(size=count))
        return a/max(.0001,a.std())
    def swells(k):
        return np.interp(np.arange(n),np.linspace(0,n,k),gaussian_filter1d(r(0,1,k),1.3))
    def add(start,s):
        j=int(start*rate)%n
        cut=min(n-j,len(s))
        y[j:j+cut]+=s[:cut]
        if cut<len(s):y[:len(s)-cut]+=s[cut:]
    if key in ['Foreshore','Hullwash']:
        y+=band(n,170,680)*(.009+.069*swells(sec*3))
        y+=band(n,600,3500)*(.003+.018*swells(sec))
        now=-1.2
        while now<sec:
            # Shoaling, small shore break, fizz and a long draw back across shingle.
            now+=r(.67,2.67)
            v=r(.36,1.27)
            t=time(r(1.14,2.74))
            env=(1-np.exp(-t*19))*np.exp(-3.5*t)*(1+.15*np.sin(t*18))
            add(now,v*env*(band(len(t),165,700)*.295+.135*band(len(t),640,2200)))
            add(now+.19,v*band(len(t),1690,6810)*.049*np.maximum(0.,np.sin(t*np.pi/t[-1]))**1.63)
            for i in range(193):
                j=r(.011,.75)
                f=np.exp(r(np.log(330.),np.log(3400.)))
                tt=time(.066)
                k=r(96,210)
                note=np.sin(2*np.pi*f*(tt+tt**2*r(.65,3.1))+r(0,6))*np.exp(-tt*k)*(1.-np.exp(-tt*1500))
                add(now+j,v*note*r(.058,.32)*np.exp(-j*2.))
        if key=='Hullwash':
            for start in np.arange(1.,sec,4.53):
                t=time(.76)
                a=(1-np.exp(-t*18))*np.exp(-6*t)*(.38+.62*np.sin(132*t+12*np.sin(18*t))**2)
                f=r(153,205)
                add(start+r(0,3),.26*a*(np.sin(t*f*tau+64*t*t)+.38*np.sin(2.07*f*t*tau)))
    else:
        y+=band(n,116,376)*(.041+.22*swells(sec))
        y+=band(n,1300,5660)*(.007+.057*swells(sec*3)**2)
        for _ in range(sec*4):
            t=time(r(.11,.62))
            add(r(0,sec),r(.01,.078)*band(len(t),1900,8200)*np.sin(np.pi*t/t[-1])**2)
        # Separate birds in the olive canopy and across the reed mat.
        starts=[1.4,9.4,20.6,31.5] if key=='Olive' else [4.6,15.35,25.23,35.38]
        for start in starts:
            freq=r(2550.,3680.) if key=='Olive' else r(1920.,2780.)
            vol=r(.15,.43)
            for _ in range(R.integers(2,6)):
                d=r(.071,.205)
                t=time(d)
                u=t/d
                f=freq*(1.+r(-.2,.26)*u+.128*np.sin(u*4.5+r(0,4))+.019*np.sin(u*23))
                ph=tau*np.cumsum(f)/rate
                env=np.sin(np.pi*u)**1.7
                add(start,vol*(np.sin(ph)+.105*np.sin(2*ph))*env)
                add(start+.063,vol*np.sin(ph)*env*.12)
                start+=d+r(.034,.138)
    # Loop with a gentle equal power crossfade, including the decay of water hits.
    k=rate
    u=np.linspace(0,np.pi/2,k)
    y[:k]=np.cos(u)*y[-k:]+np.sin(u)*y[:k]
    y=y[:-k]
    y-=y.mean()
    y*=min(.091/np.sqrt(np.mean(y*y)),.91/np.max(np.abs(y)))
    assert abs(y[0]-y[-1])<.34 and np.isfinite(y).all()
    wavfile.write(root/('Cove'+key+'.wav'),rate,np.int16(32767*y))
    print(key,len(y)//rate,'s, RMS',round(float(np.sqrt(np.mean(y*y))),4))
if __name__=='__main__':
    root.mkdir(parents=True,exist_ok=True)
    for i,k in enumerate(sources):make(k,[32,38,42,44][i],60603+i)
