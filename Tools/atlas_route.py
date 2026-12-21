"""A single 24 Hz pawn route. The CPU test and the stills use identical inputs."""
import street_route


def plan():
    commands, pictures = {}, {}
    # Repeat the opening walk of the torn-net scene. The scheduled pair are
    # already in earshot when we check our empty journal. No interaction yet.
    for frame in range(107):
        commands[frame] = street_route.route(frame)
    now = 107

    def tap(key, wait=8, picture=None):
        nonlocal now
        now += wait
        commands[now] = ['Input.+key ' + key + ' 1']
        commands[now + 1] = ['Input.-key ' + key]
        if picture:
            pictures[now + 5] = picture

    def places(name):
        tap('J', 12)
        tap('Four', picture=name)

    places('Empty page at the net rack')
    tap('Right')                  # No other sheets visited.
    tap('E')                      # No marker can be set here yet.
    tap('M', picture='Same coastline on the map')
    tap('One')                    # A trip cannot start from the journal.
    tap('T')                      # Nor can reading send the player to bed.
    tap('M')
    tap('J')
    tap('Q', picture='Join the fishermen')
    tap('BackSpace')              # Leave without finishing their conversation.
    tap('P', 12)
    tap('E', 94)                  # Examine the catch. Leave it unsorted.
    tap('BackSpace', 16)
    places('Unfinished catch and street encounter')
    tap('J')
    tap('E', 16)                  # Second visit must not create another pin.
    tap('A', 22)
    tap('D', 18)
    tap('D', 18)
    tap('P', 18)
    tap('E', 321)                 # Walk across town and put down the basket.
    tap('BackSpace', 16)
    places('Market, shore and torn net')
    tap('J')
    tap('T', 12)
    tap('P', 12)
    tap('E', 190)                 # Enter the house to record the actual door.
    places('All four entries')
    tap('Down')
    tap('Up')
    tap('F', picture='Story filter')
    tap('F', picture='Street filter')
    tap('F', picture='Rest filter')
    tap('F')                      # All branches again.
    tap('V', picture='Magnified map')
    tap('M', picture='Magnified world map')
    tap('M')
    tap('V')
    tap('E', picture='Tracked entry')
    tap('E')
    tap('J')
    tap('F10', 12)                # Save-isolated campaign reload, beside the bed.
    places('Restored atlas')
    tap('E')                      # Track the unfinished stall on the way out.
    tap('J')
    tap('U', 12)
    tap('E', 86, 'Street direction')
    tap('M', 30, 'Reopened from street')
    tap('E')                      # Clear guidance. Keep all discoveries.
    tap('M')
    return commands, pictures, now + 15


COMMANDS, SHOTS, LENGTH = plan()


def route(frame):
    return COMMANDS.get(frame, [])
