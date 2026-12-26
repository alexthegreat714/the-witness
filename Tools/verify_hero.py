"""Run the local camera and listening check. Shipping requires the Argus launcher."""
from pathlib import Path
import argparse
import os
import subprocess
import sys
import tempfile
from capture_witness import ROOT, PROJECT, UE


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--editor-null', action='store_true', help='CPU-only UE editor test')
    editor = parser.parse_args().editor_null
    work = PROJECT.parent/'Saved/SkyPlay'
    if editor:
        exe = UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
        options = [str(PROJECT), '/Game/FirstCatch/Kinneret', '-game', '-nullrhi', '-NoShaderCompile',
                   '-DDC=(InstalledEnginePak,Local)', '-DDC-ForceMemoryCache', '-NoZenAutoLaunch',
                   '-Multiprocess', '-corelimit=4',
                   '-LocalDataCachePath='+(PROJECT.parent/'DerivedDataCache/Playback').as_posix()]
    else:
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
    if not exe.is_file():
        raise SystemExit(f'Missing {exe}')
    work.mkdir(parents=True, exist_ok=True)
    test = Path(tempfile.mkdtemp(prefix='TestHero-', dir=work))
    args = [str(exe), *options, '-nosound', '-NoSplash', '-unattended', '-UserDir='+test.as_posix(),
            '-UseFixedTimeStep', '-FPS=24', '-nop4', '-NoTrace', '-NoLoadingScreen',
            '-WitnessPreview', '-BanksPreview', '-MarketPreview', '-StreetPreview', '-CheckCookedHero']
    log = test/'session.log'
    if editor:
        args.extend(['-abslog='+str(log), '-forcelogflush'])
    print('Running', exe.name, test.name, flush=True)
    with subprocess.Popen(args, cwd=exe.parent, creationflags=subprocess.CREATE_NO_WINDOW,
                          stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                          stderr=subprocess.STDOUT) as proc:
        try:
            proc.wait(timeout=360)
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=15)
    audit = f'WitnessHero-{proc.pid}.qa'
    markers = list(test.rglob(audit))
    if editor and not markers:
        markers = list((PROJECT.parent/'Saved').glob(audit))
    if editor and log.is_file():
        errors = ('save=0', 'Fatal error', 'Ensure condition')
        lines = log.read_text(errors='replace').splitlines()
        for line in lines:
            if any(tag in line for tag in (*errors, 'STREET_PHASE id=0', 'STREET_JOURNAL', 'HOURS ')):
                print(line)
        if any(err in line for err in errors for line in lines):
            raise SystemExit(f'Unreal reported errors in {log}')
    if proc.returncode != 0 or len(markers) != 1:
        raise SystemExit(f'Player exit {proc.returncode}, expected one {audit} in {test}')
    result = markers[0].read_text(encoding='ascii').strip()
    print('Unreal result', result)
    if not result or result.splitlines()[0] != 'PASS lines=7 heard=1 mode=0 failures=none':
        raise SystemExit(f'Camera or listening check failed. See {markers[0]}')
    if any(test.rglob('Jordan-v1*')):
        raise SystemExit('Unexpected persistent checkpoint in isolated session')
    print('Verified wall movement, crouch, shoulder swap, listening, journal memory, cover exit and view cycle.')


if __name__ == '__main__':
    main()
