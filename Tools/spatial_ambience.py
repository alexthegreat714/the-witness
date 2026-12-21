"""Render the mono Cove emitters from camera samples in silent Unreal captures."""
import math
import re
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, resample_poly, sosfilt
from landing_audio import sources, bank_sources, root

# Use the runtime curve and the level installers' coordinates in centimetres.
config = Path(__file__).resolve().parents[1]/'Unreal/Source/Witness/ShoreMix.inl'
profiles = {key: tuple(map(float, values.split(','))) for key,values in
            re.findall(r'^COVE_SOUND\((\w+),([^)]+)\)',config.read_text(),re.M)}
emitters = {k:(k,*pos) for k,pos in sources.items()} | bank_sources


def emitter_gains(ears, name):
    """Frame gains and air absorption, before geometry-dependent occlusion."""
    cue, x,y,z,inner,falloff,volume = emitters[name]
    trim,cap,edge,air,far,low = profiles[cue]
    dx,dy,dz = np.array([x,y,z])[:,None] - ears[:,:3].T
    d = np.sqrt(dx*dx + dy*dy + dz*dz)
    beyond = np.maximum(0., d-min(inner,cap))
    level = volume*trim*np.power(10., edge*beyond/(20*falloff))
    level[beyond >= falloff] = 0.
    yaw = np.radians(ears[:,3])
    pan = .83*(dy*np.cos(yaw)-dx*np.sin(yaw))/np.maximum(1.,d)
    pan *= np.clip((d-48)/182,0.,1.)
    gains = level[:,None]*np.sqrt(np.column_stack((1-pan,1+pan))*.5)
    return gains, np.minimum(1.,beyond/min(air,falloff))


def ambience(ears, rate=48000, fps=24, start=0):
    """Stereo mix with continuous panning and a crossfade between filter bands.

    Never loudness-normalize a route. An out-of-range source stays silent.
    """
    ears = np.asarray(ears, dtype=float)
    if ears.ndim != 2 or ears.shape[1] != 4 or not np.isfinite(ears).all():
        raise ValueError('Expected one x, y, z, yaw sample per frame')
    n = len(ears)*rate//fps
    stereo = np.zeros((n,2))
    frames = np.arange(len(ears))
    clock = np.arange(n)*(fps/rate)
    for name, (cue,*_) in emitters.items():
        gains, absorption = emitter_gains(ears,name)
        if not gains.any():
            continue
        hz, pcm = wavfile.read(root/f'Cove{cue}.wav')
        g = math.gcd(hz,rate)
        loop = resample_poly(pcm.astype(float)/32768.,rate//g,hz//g)
        samples = np.take(loop,np.arange(n)+round(start*rate),mode='wrap')
        far,low = profiles[cue][-2:]
        # Four log-spaced cutoffs approximate the continuously variable LPF.
        filtered = np.zeros(n)
        for i,cutoff in enumerate(np.geomspace(min(rate*.48,16500),far,4)):
            weight = np.maximum(0.,1.-np.abs(absorption*3-i))
            if weight.any():
                sos = butter(2,[low,cutoff],fs=rate,btype='bandpass',output='sos')
                filtered += sosfilt(sos,samples)*np.interp(clock,frames,weight)
        for ch in range(2):
            stereo[:,ch] += filtered*np.interp(clock,frames,gains[:,ch])
    return stereo
