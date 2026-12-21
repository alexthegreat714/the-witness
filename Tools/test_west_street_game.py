"""Play the student's Jordan to Tiberias detour through real input, with NullRHI."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.argv.append('--pilgrim')
import capture_witness as c


def steps():
    # The fourth origin choice sets the campaign's Bank flag. Open the map
    # from the Jordan, retaining that flag throughout the detour.
    actions = {i: c.banks_route(i) for i in range(-10, 80)}
    def press(frame, key, held=1):
        actions.setdefault(frame, []).append('Input.+key ' + key + ' 1')
        actions.setdefault(frame+held, []).append('Input.-key ' + key)
    press(94, 'M')
    press(108, 'Two')
    press(125, 'W', 49)
    press(254, 'Q')
    press(282, 'Two')
    press(286, 'One')  # A second tap must not grant more XP or change the answer.
    press(292, 'S', 20)  # Release focus before the actors finish speaking.
    press(636, 'M')
    press(645, 'Eight')
    return actions


def check(log):
    assert not any(s in log for s in ('Fatal error', 'Ensure condition failed', 'save=0'))
    before, west = log.split('WEST travel area=2')
    assert 'BANKS stage=12 origin=6 page=0' in before
    street, after = west.split('WEST returned to campaign stage=12')
    assert 'BANKS stage=12 origin=6 page=0' in after
    assert street.count('STREET_JOIN id=13') == 1
    assert street.count('STREET_ANSWER') == 1
    answer = 'STREET_ANSWER id=13 answer=2 pawn=1 move=1 look=1'
    assert answer in street
    exit_match = re.search(r'STREET_LEAVE id=13 distance=(\d+)', street)
    # Runtime logs to the nearest centimetre.
    assert exit_match and 435 <= int(exit_match.group(1)) < 980
    assert street.index(answer) < exit_match.start() < street.index('STREET_PHASE id=13 phase=6 answer=2')
    assert 'STREET_PHASE id=13 phase=7 answer=2' in street
    assert 'WEST complete job=' not in street
    xp = re.compile(r'PRACTICE craft=(\d+) trade=(\d+) insight=(\d+) fellowship=(\d+) save=1')
    start = list(map(int, xp.findall(before)[-1]))
    # Map discovery and joining can also save. Check both sides of the
    # actual answer, including the repeat tap and the return to the Jordan.
    pending, answered = street.split(answer)
    assert all(list(map(int, row)) == start for row in xp.findall(pending))
    start[2] += 1
    assert xp.search(answered) and xp.search(after)
    saved = xp.findall(answered) + xp.findall(after)
    assert len(saved) >= 2 and all(list(map(int, row)) == start for row in saved), saved
    print('Jordan -> Tiberias -> Jordan passed. One Insight, free controls, independent departure.')


with tempfile.TemporaryDirectory(prefix='WestStreet-', dir=c.PROJECT.parent/'Saved') as tmp:
    folder = Path(tmp)
    scripts = folder/'Binaries'
    scripts.mkdir()
    actions = steps()
    for i in range(-10, 666):
        commands = actions.get(i, [])
        commands.append('quit' if i == 665 else 'defer exec ' + (scripts/f'{i+11:04}.txt').as_posix())
        (scripts/f'{i+10:04}.txt').write_text('\n'.join(commands)+'\n')
    log = folder/'session.log'
    args = [str(c.UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'), str(c.PROJECT), '/Game/FirstCatch/Kinneret',
            '-game', '-nullrhi', '-NoShaderCompile', '-nosound', '-unattended', '-nop4', '-NoSplash', '-NoTrace',
            '-NoLoadingScreen', '-UseFixedTimeStep', '-FPS=24', '-corelimit=4', '-WitnessPreview', '-BanksPreview',
            '-StreetPreview', '-Exec='+(scripts/'0000.txt').as_posix(), '-abslog='+str(log), '-forcelogflush',
            '-DDC=(InstalledEnginePak,Local)', '-LocalDataCachePath='+(c.PROJECT.parent/'DerivedDataCache/Playback').as_posix(),
            '-DDC-ForceMemoryCache', '-NoZenAutoLaunch', '-Multiprocess']
    proc = subprocess.run(args, cwd=c.PROJECT.parent, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                          stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW, timeout=480)
    text = log.read_text(errors='replace')
    for i, line in enumerate(text.splitlines()):
        if any(k in line for k in ('BANKS stage=', 'WEST ', 'PRACTICE ', 'STREET_', 'Fatal error', 'Ensure condition')):
            if 'STREET_EAR' not in line or i % 35 == 0:
                print(line)
    assert proc.returncode == 0
    check(text)
