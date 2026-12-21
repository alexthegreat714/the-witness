"""One 24 Hz player route for NullRHI tests and rendered Unreal stills."""


def plan():
    commands, pictures = {}, {}
    now = 0

    def tap(key, delay=10, shot=None, offset=6):
        nonlocal now
        now += delay
        commands[now] = [f'Input.+key {key} 1']
        commands[now + 1] = [f'Input.-key {key}']
        if shot:
            pictures[now + offset] = shot

    # Bread, another attempt during the meal cooldown, then paid physical work.
    tap('G', 16, 'At the bakery')
    tap('Two')
    tap('G')
    tap('Two')
    tap('BackSpace')
    tap('N', 14)
    tap('P', 12, 'Carrying the load to the fish stall', 95)
    tap('E', 226, 'At the fish stall')
    tap('J', 16)
    tap('Five', shot='Health and strength after eating and working')
    tap('Four', shot='Food in Capernaum')
    tap('M')
    tap('Nine')  # This map came from the journal. No travel allowed.
    tap('M', 76)
    tap('J')

    # Preview, back out and reopen on foot before committing the trip.
    tap('M')
    tap('Nine', shot='The road to Jerusalem')
    tap('BackSpace')
    tap('M')
    tap('M')
    tap('Nine')
    tap('E', 12, 'Temple court from the return gate', 65)

    # P and U steer the pawn toward the desired desk and gate in the preview.
    for lesson, answers in enumerate((('Two', 'One', 'Three'),
                                      ('One', 'Two', 'Three'),
                                      ('Two', 'Three', 'One'))):
        for step, answer in enumerate(answers):
            target = (step + lesson) % 3 + 1
            tap('P', 80 if not (lesson or step) else 16)
            if lesson == 0:
                pictures[now + 140] = {1: 'Reading desk', 2: 'Lesson bench', 3: 'Writing desk'}[target]
            tap('E', 158 if step == 1 and not lesson else 148,
                ('Two stones', 'Before sunset', 'At the gate')[lesson] if step == 0 else None)
            if lesson == step == 0:
                tap('One', shot='The teacher offers a clue')
            tap(answer)
            if lesson == step == 0:
                tap('F10', 14)  # Reload before moving on to the second question.
                tap('J', 28)
                tap('Four')
                tap('J')

    tap('P', 16)  # Return to the reading desk. Repeating today must not pay.
    tap('E', 148)
    tap('J', 18)
    tap('Four', shot='Three Temple cases in the atlas')
    tap('Five', shot='Study progress after three cases')
    tap('J', 76)
    tap('U', 18)
    tap('E', 219, 'Back in Capernaum', 72)
    return commands, pictures, now + 84


COMMANDS, SHOTS, LENGTH = plan()


def route(frame):
    return COMMANDS.get(frame, [])
