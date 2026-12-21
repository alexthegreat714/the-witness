"""Reproduce the Hanan's house ride at 24 Hz, then orbit and pass customs.

Run without arguments to check the plan, or use --check Captures/<take>.
Through the approved desktop gateway use --play [--hd] [--film]. Every take
uses the same save-isolated world, timing and player inputs. No camera cuts.
"""
import argparse
import math
from pathlib import Path
import re
import struct
import sys
from types import SimpleNamespace


# The journal test before the clip matches ride_home.py. It matters because
# opening the journal stops the animal and resuming builds up speed again.
# Keep this input through the original view0118.png (command 205). Hide the
# HUD after the match, ride side-on, turn back and linger at the fish stalls.
INPUTS = (
    (18, 19, 'J'), (24, 25, 'Y'), (28, 29, 'Six'), (38, 39, 'E'),
    (44, 45, 'T'), (51, 52, 'J'), (58, 59, 'T'), (70, 71, 'Y'),
    (92, 234, 'W'), (128, 129, 'J'), (137, 138, 'Y'), (145, 146, 'Three'),
    (149, 150, 'E'), (160, 161, 'J'), (211, 212, 'H'),
    (300, 427, 'W'), (427, 439, 'S'), (551, 552, 'H'), (557, 558, 'Y')
)
PANS = ((221, 278, 80.), (319, 349, -80.), (421, 466, -13.), (480, 540, 24.))
STILLS = (168, 183, 200, 205, 218, 240, 254, 266, 284, 306, 314, 321,
          330, 340, 356, 375, 397, 417, 437, 453, 478, 505, 530, 548)
FILM = range(165, 549)
LENGTH = 565


def route(frame):
    actions = []
    for begin, end, key in INPUTS:
        if frame == begin:
            actions.append(f'Input.+key {key} 1')
        if frame == end:
            actions.append(f'Input.-key {key}')
    for begin, end, degrees in PANS:
        if begin <= frame < end:
            step = math.pi/(end-begin)
            delta = degrees/.1695*math.sin(step*.5)*math.sin(step*(frame-begin+.5))
            actions.append(f'Input.+key MouseX {delta:.6f}')
        if frame == end:
            actions.append('Input.-key MouseX')
    return actions


def verify(folder):
    log = (folder/'session.log').read_text(errors='replace')
    assert not re.search(r'Fatal error|Ensure condition|save=0|Failed to compile Material|'
                         r'HERO costume surface missing|HITCH (blocked|no-room)|Missing street VO', log, re.I)
    assert 'MARKET merchants joints=35/35' in log and 'HOME track site=0' in log
    rides = re.findall(r'HITCH (mount|dismount) x=([-\d.]+).*? on=(\d) region=0', log)
    assert [(event, seat) for event, x, seat in rides] == [('mount','1'), ('dismount','0')], rides
    assert float(rides[0][1]) - float(rides[1][1]) > 3000., rides
    count = int((folder/'frames.txt').read_text())
    samples = STILLS if count == len(STILLS) else FILM
    assert count == len(samples) == len(list(folder.glob('view*.png')))
    # The display prefix is stamped on flush. Blocked log writes can cause
    # several updates to share a stamp. The actual 24 Hz simulation logs
    # exactly one listener per step, before each PNG. Count, never deduplicate.
    ears, shots, gait = [], [], {}
    for row in log.splitlines():
        if match := re.search(r'STREET_EAR xyz=([-\d.]+),([-\d.]+),([-\d.]+) yaw=([-\d.]+)', row):
            ears.append(tuple(map(float,match.groups())))
        if match := re.search(r'RIDE_GAIT phase=([\d.]+) pace=([\d.]+) trot=([\d.]+) plant=([\d.]+)', row):
            gait[len(ears)-1] = tuple(map(float,match.groups()))
        if match := re.search(r'Tracing Screenshot "view(\d+)" taken with size: (\d+) x (\d+)', row):
            shots.append((len(ears)-1,*map(int,match.groups())))
    assert len(ears) == LENGTH+3 and len(shots) == count, (len(ears), len(shots))
    dimensions = shots[0][2:]
    assert dimensions in ((1280,720), (1920,1080)), dimensions
    # Compare engine ticks to the corresponding input. In a fixed-step
    # film each PNG must be from the exact next tick with a fresh listener.
    for i, frame in enumerate(samples):
        tick, number, w, h = shots[i]
        assert (tick,number) == (frame+1,i), (frame, tick, number)
        assert (w,h) == dimensions, (tick,w,h)
        commands = (folder/'Binaries'/f'{frame:04d}.txt').read_text()
        assert f'/view{i:04d}.png -nosuffix' in commands and f'/Binaries/{frame+1:04d}.txt' in commands
        file = folder/f'view{i:04d}.png'
        with file.open('rb') as stream:
            header = stream.read(24)
            stream.seek(-8,2)
            assert stream.read(4) == b'IEND', file
        assert header[:8] == b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',header[16:]) == dimensions, file
    xs = []
    for frame in FILM:
        x,y,z,yaw = ears[frame+1]
        assert abs(y-50) < 20 and 160 < z < 235, (frame,x,y,z)
        if xs:
            assert -23. < x - xs[-1] < 3., (frame,xs[-1],x)
        xs.append(x)
    assert math.ceil(math.hypot(xs[205-FILM.start]+613, 471)/100) == 8
    assert 65. < (ears[290][3]-180) % 360 < 100., ears[290]
    assert abs(math.remainder(ears[370][3]-180, 360)) < 3., ears[370]
    assert xs[304-FILM.start] - xs[329-FILM.start] > 180., 'No side-on movement'
    assert -2700. < xs[-1] < -2200. and max(xs[-90:])-min(xs[-90:]) < 6., xs[-1]
    if gait:  # Older reference captures predate the gait trace.
        phase, pace, trot, plant = zip(*(gait[f+1] for f in FILM))
        travel = [math.remainder(b-a, 1.) for a,b in zip(phase, phase[1:])]
        assert min(travel) >= -.0001 and max(travel) < .2, 'Discontinuous hoof phase'
        assert max(pace) > 360. and max(trot) >= .95 and min(trot) <= .1
        assert all(.23 <= p <= .61 for p in plant), 'Hoof contact interval'
        assert max(pace[-72:]) < .1 and max(travel[-72:]) < .0001, 'Trotting at rest'
        print(f'PASS {sum(travel):.1f} strides, peak {max(pace)/100:.2f} m/s, planted at rest.')
    print(f'PASS {count} timed views at {dimensions}, one mount and dismount, '
          f'{(float(rides[0][1])-xs[-1])/100:.1f} m. '
          f'8 m reference view{samples.index(205):04d}, profile view{samples.index(314):04d}, '
          f'market view{samples.index(478):04d}.')
    return dimensions, [ears[t+1] for t in samples]


if __name__ == '__main__':
    arg = argparse.ArgumentParser(description=__doc__)
    action = arg.add_mutually_exclusive_group()
    action.add_argument('--check', type=Path)
    action.add_argument('--play', action='store_true')
    arg.add_argument('--hd', action='store_true')
    arg.add_argument('--film', action='store_true')
    args = arg.parse_args()
    if args.check:
        verify(args.check)
    else:
        sys.argv.extend(('--market', '--street', '--console-editor'))
        import capture_witness as c
        c.WARM = 0
        c.LENGTH = LENGTH
        c.night_route = SimpleNamespace(route=route)
        c.SAMPLES = {t:i for i,t in enumerate(FILM if args.film else STILLS)}
        assert c.FPS == 24
        c.main()
