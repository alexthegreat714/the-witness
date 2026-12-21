"""Sample the isolated Kinneret sun, book, and dusk check in a rendered game."""
from types import SimpleNamespace
import sys
sys.argv.extend(['--market', '--console-editor', '--sun-check'])
import capture_witness as c

# The same input driver runs in the shipping check. Leave a few frames
# around each transition for the render thread and the sky to catch up.
c.night_route = SimpleNamespace(route=lambda frame: [])
c.WARM = 0
c.LENGTH = 813
frames = [54, 77, 96, 102, 117, 148, 187, 237, 278, 307, 364, 380, 431, 477, 507,
          551, 643, 669, 705, 786, 810]
if '--film' in sys.argv:
    frames = range(46, 310)
c.SAMPLES = {f: i for i, f in enumerate(frames)}
if __name__ == '__main__':
    c.main()
