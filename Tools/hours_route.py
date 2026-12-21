"""Walk to the family door, use the room, sleep and return to the catch at 24 Hz."""
import sys

def schedule(check_market):
    keys, shots = {}, [3]
    frame = 0

    def tap(delay, key, shot=None):
        nonlocal frame
        frame += delay
        keys[frame] = key
        if shot is not None:
            shots.append(frame + shot)

    def go_home(walk):
        tap(12, 'T', 6)
        tap(12, 'P', walk - 7)
        tap(walk, 'E', 65)

    def sleep_until(key, approach=14):
        tap(approach, 'E', 7)
        tap(14, key, 8)
        tap(18, 'E', 123)
        # Allow the fade, the clock commit and the sky to settle before
        # interacting with the bed again. The waking player faces the mat.
        tap(132, 'J', 7)
        tap(15, 'J')

    def return_to_catch():
        tap(14, 'U', 69)
        tap(80, 'E', 26)
        tap(36, 'P', 272)
        tap(280, 'E', 11)

    # Try to use the home key in both book views. Read longer than a full
    # solar minute, then walk all the way from the shore to the family door.
    tap(6, 'J', 12)
    tap(7, 'T')
    tap(10, 'Four', 5)
    tap(8, 'M', 23)
    tap(7, 'One')
    tap(6, 'T')
    tap(16, 'M')
    tap(6, 'One')
    tap(9, 'T')
    tap(13, 'J')
    go_home(172)
    tap(78, 'J', 23)
    tap(14, 'T')
    tap(16, 'Four')
    tap(10, 'M', 12)
    tap(7, 'T')
    tap(12, 'M')
    tap(25, 'J')
    tap(14, 'I', 64)
    tap(74, 'E', 20)
    tap(30, 'O', 64)
    tap(74, 'E', 25)
    tap(42, 'Y', 62)
    tap(78, 'E', 24)
    tap(36, 'P', 70)
    tap(80, 'E', 6)
    tap(12, 'Seven', 9)
    tap(20, 'BackSpace')
    tap(12, 'J', 7)
    tap(14, 'J')
    for wake in ('Three', 'Four', 'Five', 'Six'):
        sleep_until(wake)
    if check_market:
        tap(17, 'F10', 13)   # Isolated round trip through the real resume code.
        return_to_catch()  # Midnight. The stall must refuse the interaction.
        go_home(236)
        tap(36, 'P', 69)
        # Wake at the appointment opening. The job must still need doing.
        sleep_until('Eight', approach=80)
        return_to_catch()
        for key in ('A', 'D', 'D'):
            tap(18, key)
        tap(18, 'J', 7)
        for page in ('Two', 'Three', 'Five', 'Six', 'One'):
            tap(12, page, 6)
        tap(18, 'J')
    return keys, shots, frame + 14

keys, SHOTS, LENGTH = schedule('--check-door' in sys.argv)

def home_film():
    # A short cut of the furnished room, filmed from the actual player camera.
    # Hold the frame long enough to read the ink before committing to a watch.
    actions={10:'T',32:'P',186:'E',269:'I',358:'E',411:'O',503:'E',
             577:'Y',664:'E',710:'P',814:'E',835:'Six',915:'E',
             1075:'E',1097:'Eight',1178:'E'}
    cuts=[(145,180),(192,265),(313,391),(486,564),(649,695),
          (767,814),(841,1074),(1104,1326)]
    return actions,[i for a,b in cuts for i in range(a,b)],1329

def route(i):
    commands=['FOV 76'] if i==0 else []
    if i in keys:commands.append('Input.+key '+keys[i]+' 1')
    if i-1 in keys:commands.append('Input.-key '+keys[i-1])
    return commands
