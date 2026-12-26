"""Check the lakeshore, lane, market and house against Unreal's offline master mix."""
import argparse
from array import array
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import wave

from capture_witness import ROOT, PROJECT, UE


def inspect(marker, out):
    result = marker.read_text(encoding='ascii').strip()
    print(result)
    lines = result.splitlines()
    if not lines or 'offline-mix' in lines[0]:
        raise SystemExit('No offline master recording. See ' + str(marker))
    settings = {k: int(v) for k, v in (item.split('=') for item in lines[-1].split())}
    rate, channels = settings['rate'], settings['channels']
    raw = marker.with_suffix('.f32')
    if raw.stat().st_size != 4 * settings['samples'] or settings['samples'] % channels:
        raise SystemExit('Incomplete Unreal master mix')
    pcm = array('f')
    with raw.open('rb') as stream:
        pcm.fromfile(stream, settings['samples'])
    if not all(math.isfinite(x) for x in pcm):
        raise SystemExit('Invalid PCM samples')
    peak = max(map(abs, pcm), default=0.)
    if peak <= 1.e-7:
        raise SystemExit('Silent recording')
    duration = len(pcm) / channels / rate
    print(f'Offline mix {duration:.2f}s, {rate} Hz, {channels} channel(s), peak {peak:.5g}')
    levels, water = {}, {}
    for line in lines[1:-1]:
        name, *parts = line.split()
        fields = dict(item.split('=') for item in parts)
        first, last = (int(fields[key]) / settings['frames'] for key in ('start', 'end'))
        clip = pcm[round(first * len(pcm) / channels) * channels:round(last * len(pcm) / channels) * channels]
        rms = math.sqrt(sum(x*x for x in clip) / len(clip))
        levels[name] = 20 * math.log10(rms) if rms else -math.inf
        water[name] = float(fields['water'])
        print(f'{name:8s} {first*duration:5.2f}-{last*duration:5.2f}s  {levels[name]:7.2f} dBFS RMS')
    # One gain for the entire take, never normalize individual locations.
    gain = .9 / peak
    path = out/'Shore-to-house.wav'
    with wave.open(str(path), 'wb') as wav:
        wav.setparams((channels, 2, rate, 0, 'NONE', 'not compressed'))
        wav.writeframes(array('h', (round(x * gain * 32767) for x in pcm)).tobytes())
    print(f'Preview {path} (uniform gain {20*math.log10(gain):+.2f} dB)')
    if lines[0] != 'PASS failures=none':
        raise SystemExit(f'Unreal route failed. See {marker}')
    if not water['shore'] > water['lane'] > water['market'] == water['home'] == 0:
        raise SystemExit('Expected water to recede inland and stop before the stall and home')
    if not (levels['shore'] > levels['lane'] > levels['market'] > -math.inf
            and levels['shore']-levels['market'] >= 12):
        raise SystemExit('Expected the measured mix to recede from shore to lane to market')
    if levels['shore'] - max(levels['market'], levels['home']) < 10.:
        raise SystemExit('Less than 10 dB drop from shore to market or house')
    print('Verified shore falloff, market and indoor attenuation.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--shipping', action='store_true', help='requires an approved Argus task')
    mode.add_argument('--inspect', type=Path, help='repeat analysis of a saved WitnessShore-*.qa without launching')
    config = parser.parse_args()
    if config.inspect:
        inspect(config.inspect, config.inspect.parent)
        return
    work = PROJECT.parent/'Saved/SkyPlay'
    if config.shipping:
        sys.path.insert(0, str(ROOT.parents[1]))
        from common.argus_provenance import current
        from common.forge_resources import forge_gpu_block
        if not os.environ.get('ARGUS_3090_URL') or not current():
            raise SystemExit('Approved desktop task required')
        block = forge_gpu_block('desktop')
        if block:
            raise SystemExit(block)
        base = work/'Standalone/Windows'
        if not (base/'Witness.exe').is_file() or any(work.glob('*.lease')):
            raise SystemExit('Missing standalone player or stream active')
        exe = base/'Witness/Binaries/Win64/Witness-Win64-Shipping.exe'
        options = ['-RenderOffscreen', '-Windowed', '-ForceRes', '-ResX=1280', '-ResY=720', '-NoVSync']
    else:
        exe = UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
        options = [str(PROJECT), '/Game/FirstCatch/Kinneret', '-game', '-nullrhi', '-NoShaderCompile',
                   '-DDC=(InstalledEnginePak,Local)', '-DDC-ForceMemoryCache', '-NoZenAutoLaunch',
                   '-Multiprocess', '-corelimit=4',
                   '-LocalDataCachePath='+(PROJECT.parent/'DerivedDataCache/Playback').as_posix()]
    if not exe.is_file():
        raise SystemExit(f'Missing {exe}')
    work.mkdir(parents=True, exist_ok=True)
    test = Path(tempfile.mkdtemp(prefix='TestShore-', dir=work))
    args = [str(exe), *options, '-sound', '-DeterministicAudio', '-NoFisherVoice',
            '-NoSplash', '-unattended', '-UserDir='+test.as_posix(), '-UseFixedTimeStep', '-FPS=24',
            '-nop4', '-NoTrace', '-NoLoadingScreen', '-WitnessPreview', '-BanksPreview',
            '-MarketPreview', '-CheckCookedShore']
    log = test/'session.log'
    if not config.shipping:
        args.extend(['-abslog='+str(log), '-forcelogflush'])
    print('Running', exe.name, test.name, flush=True)
    start = time.time()
    with subprocess.Popen(args, cwd=exe.parent, creationflags=subprocess.CREATE_NO_WINDOW,
                          stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                          stderr=subprocess.STDOUT) as proc:
        try:
            proc.wait(timeout=360)
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=15)
    audit = f'WitnessShore-{proc.pid}.qa'
    markers = list(test.rglob(audit))
    if not config.shipping and not markers:
        markers = [p for p in (PROJECT.parent/'Saved').glob(audit) if p.stat().st_mtime>=start]
    if proc.returncode != 0 or len(markers) != 1:
        raise SystemExit(f'Player exit {proc.returncode}, expected one {audit} in {test}')
    if log.is_file():
        for line in log.read_text(errors='replace').splitlines():
            if any(err in line for err in ('save=0', 'Fatal error', 'Ensure condition')):
                raise SystemExit(f'{line}\nSee {log}')
    if any(test.rglob('Jordan-v1*')):
        raise SystemExit('Unexpected persistent checkpoint in isolated session')
    inspect(markers[0], test)


if __name__ == '__main__':
    main()
