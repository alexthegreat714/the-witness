"""Shared measures of Capernaum: the size of each house and the way from map metres to the town's own."""
import math
import numpy as np

KIT = dict(A=(20, 22), B=(20, 24), C=(20, 25), D=(15, 17), E=(11, 13), simon=(20.4, 27), family=(18, 21), avtalion=(25, 30), store=(12, 15), synagogue=(15, 18), centurion=(26, 30), post=(18, 22), bath=(14, 20), hall=(13, 15), mikveh=(10, 12), shed=(22, 9), saltshed=(6, 7.6))
# Where the street door stands along the front, from the middle
GATE = dict(A=2.3, B=0., C=2.6, D=-1.2, E=-1.2, simon=-7.3, family=.1, avtalion=-.2, store=1.6, centurion=0., post=0., bath=0., hall=0., mikveh=0., shed=0., saltshed=0.)
PLACES = dict(capernaum=((1122.3, 581.9), 29.), magdala=((470., 1210.), 72.), chorazin=((1055., 140.), 0.), bethsaida=((1790., 100.), 0.), tiberias=((790., 1970.), 0.), hippos=((2157.5, 1991.), -16.9), wilds=((0., 0.), 0.))
CENTRE, TURN = PLACES['capernaum']
C, S = math.cos(math.radians(TURN)), math.sin(math.radians(TURN))


def use(name):
    """Measure from another town."""
    global CENTRE, TURN, C, S
    CENTRE, TURN = PLACES[name]
    C, S = math.cos(math.radians(TURN)), math.sin(math.radians(TURN))


def town(x, y):
    """Metres along the shore and inland, from map metres."""
    x, y = np.asarray(x, float)-CENTRE[0], np.asarray(y, float)-CENTRE[1]
    return x*C-y*S, -x*S-y*C


def ground(a, b):
    return CENTRE[0]+a*C-b*S, CENTRE[1]-a*S-b*C


def house(h, a, b):
    """Metres from a house's middle, along its own sides."""
    c, s = math.cos(math.radians(h['turn'])), math.sin(math.radians(h['turn']))
    a, b = a-h['a'], b-h['b']
    return a*c+b*s, -a*s+b*c
