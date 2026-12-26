"""Everyone who lives in Capernaum, where they sleep and what they do all day, from the storyboard.
Writes Unreal/Content/Town/capernaum.json. An hour of the day is two minutes in the game."""
import json, math, random
import numpy as np
from capernaum_people_houses import Walk, load, inside, C, S, root

W = Walk()
plan, things, H = load()
rng = random.Random(33)
STAND, SIT, LIE, AWAY = range(4)
SALTER, MIRIAM, WIDOW, COOK, CLERK = range(5)

# Household: the house they live in, then name:who:trade. m f are grown, o w are old, b g and a number are children of that age.
# U8's own gate opens on a bank too steep to climb, so its people live next door. Some of the poor share a yard.
PEOPLE = '''
S1|S1 the family|Hanan:m:hanan Miriam:f:miriam Eleazar:m:eleazar Tamar:g10:tamar
S2|S2 Simon and Andrew|Simon:m:fisher Sarah:f:wife Leah:g7:child Abigail:w:oldwife Andrew:m:fisher Zipporah:f:wife
S3|S3 Yoezer the elder|Yoezer:o:elder Michal:w:oldwife
S4|S4 Old Yohana|Yohana:w:healer
S5|S5 Martha the baker|Martha:f:baker Shaul:m:carrier Hanoch:b12:child Elam:b9:child
S6|S6 Shallum the net-maker|Shallum:m:netmaker Salome:f:gossip Keziah:g12:child
S7|S7 Elnathan|Elnathan:m:overseer Nehushta:f:wife
S8|S8 Matthan the cloth trader|Matthan:o:cloth Bani:m:cloth
S9|S9 Asher|Asher:m:foreman Hoglah:f:wife
S10|S9 Asher|Iddo:m:mason Taphath:f:wife Abiah:g9:child
H1|H1 Zebedee|Zebedee:o:zebedee Salome:f:wife James:m:zebedee John:m:zebedee Ammiel:m:zebedee Shema:m:zebedee
H2|H2 Nebat|Nebat:m:fisher Serah:f:wife Dinah:g10:child Hezekiah:b9:child
H3|H3 Old Malluch|Malluch:o:malluch
H4|H4 Amariah|Amariah:m:fisher Naarah:f:wife
H5|H5 Hannah|Hannah:w:hannah
H6|H6 Ezer|Ezer:m:fisher Ednah:f:wife
H7|H7 Jakim|Jakim:m:jakim
H8|H8 Raddai|Raddai:m:boatman Jemima:f:wife
H9|H9 Tobi the boatwright|Tobi:o:boatwright Joel:b11:yardboy
H10|H10 Mattaniah|Mattaniah:m:fisher Azubah:f:wife Ahiezer:m:fisher Jaasiel:b14:fisher
H11|H11 Shephatiah|Shephatiah:m:fisher Jerioth:f:wife
H12|H12 Mesha|Mesha:m:fisher Bilhah:f:wife Ozem:o:salter
H13|H12 Mesha|Jemuel:m:fisher Helah:f:wife Rina:g12:child Yael:g9:child Sela:g6:child
H14|H6 Ezer|Yoram:m:fisher Zemirah:w:oldwife
H15|H2 Nebat|Pashhur:m:fisher Neta:f:wife
W1|W1 Avtalion|Avtalion:o:avtalion Yair:m:yair Shelamzion:w:housekeeper Pedaiah:m:steward Gedaliah:m:nightguard Bithiah:f:servant Atalya:f:servant
W2|W2 Levi|Levi:m:levi
W3|W3 Nahum|Nahum:m:fishmonger Hamutal:f:wife
W4|W4 Hilkiah|Hilkiah:m:grain Jecoliah:f:wife
W5|W5 Merab|Merab:w:oil Libni:m:oil
W6|W6 Gaddiel's wine shop|Gaddiel:m:wine Zibiah:f:wine
W7|W7 Shimei|Shimei:o:beggar
W8|W8 Zebulun the carter|Zebulun:m:carter Atarah:f:wife
W9|W8 Zebulun the carter|Mahalath:f:yarn
E1|E1 Shiphrah|Shiphrah:w:thread Natan:m:laborer
E2|E2 Abiud the rope-maker|Abiud:m:ropemaker Hodiah:f:wife Ittai:b10:child Tirzah:g8:child
E3|E3 Obed|Obed:m:laborer Puah:f:reaper Keturah:g11:child Tola:b9:child
E4|E4 Elisheba|Elisheba:w:elisheba Asa:b10:child
E5|E5 Rizpah|Rizpah:w:weaver
E6|E6 Bela|Bela:m:basketmaker Ahlai:f:wife Jeush:b12:child
E7|E7 Ithra|Ithra:m:laborer Nogah:f:wife
E8|E8 Zabdi|Zabdi:m:laborer Toah:f:reaper child:b8:child child:g7:child child:b6:child child:g5:child
E9|E9 Jerusha|Jerusha:w:widow
E10|E10 Rachel|Rachel:w:widow
E11|E6 Bela|Ahiam:o:oldman Deborah:w:oldwife
E12|E3 Obed|Shobal:m:muscle
U2|U2 Uzziel|Uzziel:m:farmer Achsah:f:farmwife Gad:b14:farmer
U3|U3 Ira|Ira:m:farmer Judith:f:farmwife Adah:g11:child
U4|U4 Amos|Amos:m:farmer Keren:f:farmwife
U5|U5 Azgad|Azgad:m:farmer Tova:f:farmwife Heled:m:farmer Zur:b13:farmer
U6|U6 Bukki|Bukki:m:carpenter Shua:f:wife
U7|U7 Shelah|Shelah:m:farmer Hodesh:f:farmwife
U8|House 47|Shemaiah:m:potter Rivkah:f:wife Avi:b11:child
X1|Benjamin's olive press|Benjamin:m:press Ahinoam:f:wife
X2|E8 Zabdi|Zakkai:m:kiln Hagith:f:pots
X3|E10 Rachel|Judah:m:tanner Zillah:f:wife Zeri:b13:tanner
X4|House 39|Yehiel:m:farmer Naamah:f:farmwife Rapha:m:farmer Mibhar:m:farmer Ozni:b11:child
X5|House 48|Gera:m:goatherd Zeruah:f:wife Benaiah:b11:goatherd
X6|Centurion's house|Marcellus:m:centurion Phoebus:m:cook Philon:m:philon Syros:b14:stable Tychon:m:house Theodotos:o:tutor
X7|U3 Ira|Elnaam:m:farmer Hazo:m:farmer Jaaziah:m:farmer
X8|House 48|Gershom:m:farmer
X9|House 48|Ehud:m:shepherd
'''
WORK = dict(fisher='fisherman', hanan='fisherman', eleazar='fisherman', zebedee='fisherman', wife='', oldwife='', miriam='fish seller', tamar='', child='', elder='ruler of the synagogue', healer='healer and midwife',
    baker='baker', carrier='water and wood carrier', netmaker='net-maker', gossip='', overseer='market overseer', cloth='cloth trader', foreman='foreman at the synagogue', mason='stonemason', malluch='retired fisherman', hannah='widow',
    jakim='fisherman', boatman='boatman', boatwright='boatwright', yardboy='', salter='fish salter', avtalion='tax farmer', yair='bookkeeper', housekeeper='housekeeper', steward='steward', nightguard='night guard', servant='servant',
    levi='toll collector', fishmonger='fishmonger', grain='grain dealer', oil='oil seller', wine='wine seller', beggar='beggar', carter='carter', yarn='spinner', thread='thread seller', laborer='day laborer', ropemaker='rope-maker',
    reaper='reaper', elisheba='widow', weaver='weaver', basketmaker='basket maker', widow='widow', oldman='reaper', muscle='', farmer='farmer', farmwife='farmer', carpenter='carpenter', potter='potter', press='olive presser', kiln='potter',
    pots='potter', tanner='tanner', goatherd='goatherd', centurion='centurion', cook='cook', philon='steward', stable='stable boy', house='servant', tutor='tutor', shepherd='shepherd')

spots, taken, lost = [], [], []
def yaw(da, db): return math.degrees(math.atan2(-da*S-db*C, da*C-db*S))
def spot(a, b, z, face, do, seat=0, room=.8):
    spots.append([round(a, 2), round(b, 2), round(z, 1), round(face, 1), do, int(seat)])
    if do != AWAY and room: taken.append((a, b))
    return len(spots)-1
def apart(a, b, far=.85): return all((a-p)**2+(b-q)**2 > far*far for p, q in taken)


def near(a, b, lo, hi, face='in', do=STAND, clear=.45, seat=None, where=None, toward=None):
    """A free place between lo and hi metres from a point, looking at it, away from it, or some other way."""
    for grow in (0, .8, 2, 5, 10):
        for _ in range(140):
            r, t = rng.uniform(lo, hi+grow), rng.uniform(0, 2*math.pi); x, y = a+r*math.cos(t), b+r*math.sin(t)
            if not W.ok(x, y) or W.clear(x, y) < clear*(1 if grow < 5 else .8) or not apart(x, y) or (where and not where(x, y)) or not W.lands(x, y): continue
            f = yaw(a-x, b-y) if face == 'in' else yaw(x-a, y-b) if face == 'out' else yaw(toward[0]-x, toward[1]-y) if toward else rng.uniform(0, 360)
            return spot(x, y, W.z(x, y), f, do, (do == SIT) if seat is None else seat)
    lost.append((round(a, 1), round(b, 1))); return spot(a, b, W.z(a, b), 0, AWAY)


class Home:
    def __init__(self, name):
        self.h = H[name]; self.beds = [q for k in ('Bed', 'MatRed', 'MatBlue', 'MatReed') for q in self.h.things.get(k, [])
                                       if (W.ok(q[0], q[1]) or any(W.ok(q[0]+i, q[1]+j) for i in (-.4, 0, .4) for j in (-.4, 0, .4)))]
        self.beds.sort(key=lambda q: q[4] < 0); self.stools = [q for q in self.h.things.get('Stool', []) if any(W.ok(q[0]+i, q[1]+j) for i in (-.8, 0, .8) for j in (-.8, 0, .8))]
        self.ring, self.rings, self.mine = None, 0, {}       # mine: the places of whoever is being given his day
    def yard(self, a, b): x, y = self.h.back(a, b); return abs(x) < self.h.X-.5 and abs(y) < self.h.Y-.5 and inside(self.h.R, x, y) < 0
    def bed(self):
        if self.beds:
            a, b, z, turn, _ = self.beds.pop(0); return spot(a, b, z+3, turn+90, LIE, room=0)
        for _ in range(400):
            x, y = rng.uniform(-self.h.X+1, self.h.X-1), rng.uniform(-self.h.Y+1, self.h.Y-1); a, b = self.h.spot(x, y)
            if W.ok(a, b) and W.clear(a, b) > .95 and apart(a, b, 1.3): return spot(a, b, W.z(a, b), self.h.yaw0+rng.choice((0, 90, 180, 270)), LIE)
        return self.meal()
    def meal(self):
        """The household's own circle in the yard. Each has one seat in it."""
        if 'meal' in self.mine: return self.mine['meal']
        if self.ring is None:
            best = None
            for _ in range(600):
                a, b = self.h.spot(rng.uniform(-self.h.X+1.6, self.h.X-1.6), rng.uniform(-self.h.Y+1.6, self.h.Y-1.6))
                if W.ok(a, b) and self.yard(a, b) and apart(a, b, 2.6) and (best is None or W.clear(a, b) > best[0]): best = W.clear(a, b), a, b
            self.ring = best[1:] if best else self.h.spot(0, 0)
        self.rings += 1; self.mine['meal'] = near(*self.ring, .95, 1.35, do=SIT, clear=.35); return self.mine['meal']
    def seat(self):
        """On a stool of their own if there is one free, looking into the yard."""
        if 'seat' not in self.mine: self.mine['seat'] = self.sit()
        return self.mine['seat']
    def sit(self):
        while self.stools:
            a, b, z, turn, _ = self.stools.pop(0)
            if apart(a, b): return spot(a, b, z, yaw(self.h.spot(0, 1)[0]-a, self.h.spot(0, 1)[1]-b), SIT)
        return near(*self.h.spot(0, 1), 1, 5, do=SIT, where=self.yard)
    def at(self, *kinds):
        """Standing at the mill, the oven, the loom."""
        for k in kinds:
            for a, b, *_ in self.h.things.get(k, []):
                if any(W.ok(a+i, b+j) for i in (-1.2, 0, 1.2) for j in (-1.2, 0, 1.2)): return near(a, b, .7, 1.05, clear=.3)
        return near(*self.h.spot(0, 1), 1, 5, where=self.yard, face='any')
    def door(self):
        """Just outside, by the gate, looking out."""
        g = self.h.gate; a, b = self.h.spot(g+1.7, self.h.Y+1.1); i, j = self.h.spot(g, self.h.Y); return near(a, b, 0, 1., do=SIT, face='any', toward=(2*a-i, 2*b-j), clear=.4)


WELL, OVEN, BOOTH, YARD, SHED = plan['well'], plan['oven'], plan['booth'], (133, 8), (-36, -5)
stall_open = []
def stall(k):
    """Behind the table, on the lake side, then four places in front of it."""
    q = plan['stalls'][k]; t = math.radians(q['turn']); u, v = (math.cos(t), math.sin(t)), (-math.sin(t), math.cos(t)); at = lambda x, y: (q['a']+u[0]*x+v[0]*y, q['b']+u[1]*x+v[1]*y); return at, v
def behind(k, x):
    at, v = stall(k); a, b = min((at(x+d, -1.25-e) for d in (0, .3, -.3, .6, -.6) for e in (0, .3, .6)), key=lambda p: (not W.ok(*p), not apart(*p), abs(W.clear(*p)-.5) if W.ok(*p) else 9)); return spot(a, b, W.z(a, b), yaw(*v), STAND)
buying = [0]
wells, buys, catch = [], [], []          # the places where water is drawn, goods are bought, and fish are landed
def kept(n, by): by.append(n); return n
def shop():
    k = buying[0] % 9; buying[0] += 1; at, v = stall(k); a, b = at(rng.uniform(-1, 1), 1.35); return kept(near(a, b, 0, .5, toward=at(0, 0), face='any', clear=.3), buys)
def well(): return kept(near(*WELL, 1.45, 2.4, clear=.3), wells)
def talk(a, b, n=[0]): n[0] += 1; return near(a, b, .8, 1.3)
def jetty(k, out=False):
    j = plan['jetties'][k]; b0 = 1 if k == 1 else j['b']-j['length']+3
    if out: return spot(j['a']+rng.uniform(-.4, .4), b0 if k != 3 else -28, 88, yaw(0, -1), AWAY)
    b = rng.uniform(b0+2, j['b']); return kept(near(j['a'], b, 0, .6, face='any', toward=(j['a']+rng.choice((-4, 4)), b), clear=.3), catch)
nets = [q for q in things if q[0] in ('NetHeap', 'NetRack', 'FishRack')]
def net(a, b, do=SIT):
    q = min(nets, key=lambda q: math.hypot(q[1]-a, q[2]-b)+3*sum(math.hypot(q[1]-i, q[2]-j) < 2.2 for i, j in taken)); return kept(near(q[1], q[2], 1.15, 1.8, do=do, clear=.35), catch)
def shore(a): return near(a, float(np.interp(a, *zip(*plan['shore'])))+3.4, 0, 4, face='any', toward=(a, -80), clear=.5)
barley = [q for q in json.load(open(root/'Unreal/Saved/Capernaum/town.json'))['places']['Barley']]
from capernaum_people_houses import to_town
barley = [p for p in (to_town(q[0], q[1]) for q in barley) if -170 < p[0] < 190 and p[1] < 172 and W.ok(*p)]
def field(home, side=None):
    a, b = home.h.h['a'], home.h.h['b']; close = sorted(barley, key=lambda p: math.hypot(p[0]-a, p[1]-b))[:260]; p = rng.choice(close); return near(*p, 0, 2, face='any', clear=.4)
def street(a, b, r=3, **k): return near(a, b, 0, r, face='any', **k)
PLAY = [(6, 22), (30, 9), (58, 8), (-32, 20), (-8, 30), (72, 42), (90, 68), (-50, 72), (10, 84), (-24, 112), (48, 96), (20, 58)]
def play(home, n):
    a, b = min(PLAY, key=lambda p: math.hypot(p[0]-home.h.h['a'], p[1]-home.h.h['b'])+n*23*((hash_(p)+n) % 3)); return near(a, b, .9, 2.4)
def hash_(p): return int(p[0]*7+p[1]*13) % 97
def site(): x = rng.choice(((-9.5, 48), (13, 47), (-10, 33), (13.5, 36), (1.5, 52))); return near(*x, .5, 2.6, face='any', toward=(1.5, 39), clear=.4)


def day(trade, h, who, i):
    """(hour, place) through the day. i counts the people of a trade, so that they do not all do the same."""
    old = who in 'ow'; bed = lambda t: (t, h.bed); eat = lambda t: (t, h.meal); sit = lambda t: (t, h.seat); oven = lambda t: (t, lambda: h.at('Oven', 'Cookpot')); mill = lambda t: (t, lambda: h.at('Mill', 'Mortar')); loom = lambda t: (t, lambda: h.at('Loom'))
    a, b = h.h.h['a'], h.h.h['b']; k = min(range(4), key=lambda k: abs(plan['jetties'][k]['a']-a)+(9 if k == 1 else 0))
    fish = lambda land, work, ready=15.6, back=5.4: [(back, lambda: jetty(k)), (6.6, lambda: jetty(k)) if i % 2 else (6.4, lambda: net(a, b, STAND)), (7.6, work), (10.6, land), bed(11.8), eat(14.8), (ready, lambda: net(a, b)), (17, lambda: shore(a)), eat(18.2), (19.7, lambda: jetty(k, True))]
    if trade in ('fisher', 'hanan', 'zebedee'): return fish(lambda: near(a, b-14, 0, 8, face='any'), (lambda: net(-22, 6)) if trade == 'hanan' else (lambda: jetty(k)) if trade == 'zebedee' else lambda: net(a, b))
    if trade == 'eleazar': return [(5.4, lambda: jetty(3)), (6.8, lambda: net(-22, 6)), bed(11.8), (14.7, lambda: street(-48, 120, 6)), (17, lambda: net(-22, 6)), eat(18.2), (19.7, lambda: jetty(3, True))]
    if trade == 'jakim': return [(5.4, lambda: jetty(3)), (7.5, lambda: net(a, b)), (10.5, lambda: talk(-80, 43)), bed(14.6), (17, lambda: talk(-80, 43)), (20.4, lambda: street(-66, 41, 3, do=SIT)), bed(23)]
    if trade == 'boatman': return [(6, lambda: shore(a)), (7.4, lambda: jetty(2)), (9.5, lambda: jetty(0)), eat(12.2), (14.8, lambda: jetty(2)), eat(18), bed(20.8)]
    if trade == 'wife':
        return [mill(5.1), (6, lambda: jetty(k) if h.h.h['quarter'] == 'H' and i % 2 else well()) if i % 3 else (6.2, well), (7.2, shop) if i % 2 else (8, shop), (9.6, well) if i % 3 == 0 else (9.8, lambda: talk(*[(20, 52), (-12, 63), (40, 42), (-30, 28)][i % 4])), oven(11.2), eat(12.6), loom(14.4) if i % 2 else sit(14.4), (16.4, well) if i % 3 else (16.6, h.door), oven(17.6), eat(18.6), bed(20.9)]
    if trade == 'oldwife': return [mill(5.4), (7, well), (8.4, h.door), oven(11.4), eat(12.6), bed(13.4), (15, h.door), (16.8, lambda: talk(20, 52)), eat(18.5), bed(20.4)]
    if trade == 'miriam': return [mill(5), (6, lambda: net(-18, -6, STAND)), (7.2, lambda: behind(0, 0)), oven(11.4), eat(12.6), sit(14.5), oven(17.2), eat(18.2), sit(19.8), bed(21)]
    if trade == 'tamar': return [bed(21), (5.6, well), (7.2, lambda: behind(0, .9)), eat(11.8), (12.8, lambda: play(h, 0)), eat(18.2)]
    if trade == 'child': return [(5.9, well) if i % 2 else (6.1, h.seat), (7.3, lambda: play(h, i % 3)), (9.6, shop) if i % 4 == 1 else (9.4, lambda: play(h, (i+1) % 3)), eat(12.4), (13.3, lambda: play(h, (i+2) % 3)), (15.6, lambda: shore(rng.choice((8, 30, 52, 70)) if a > -10 else rng.choice((-30, -46, -6)))), eat(18.4), bed(20)]
    if trade in ('farmer', 'reaper'): return [eat(4.9), (5.6, lambda: field(h)), (8.6, lambda: field(h)), (11.9, lambda: near(*rng.choice(barley), 0, 9, face='any', do=SIT, seat=1)) if trade == 'reaper' else eat(12), (14, lambda: field(h)), (16, lambda: field(h)), eat(18.7), bed(20.5)]
    if trade == 'farmwife': return [mill(5), (6.1, well), (7.4, lambda: field(h)), oven(11.2), eat(12.2), (14.2, lambda: field(h)) if i % 2 else loom(14.2), (16.6, h.door), oven(17.4), eat(18.7), bed(20.6)]
    if trade == 'laborer':
        spots_ = [site, lambda: jetty(2), lambda: field(h), lambda: near(-93, 72, 0, 4, face='any')]
        return [(5.3, lambda: talk(-88, 34)), (7.4, spots_[i % 4]), (10, spots_[i % 4]), (12.3, lambda: talk(-84, 35)) if i % 3 == 2 else (12.3, lambda: near(*[(-9, 50), (-78, 34), (a, b-12), (-88, 74)][i % 4], 0, 4, face='any', do=SIT)), (14, spots_[i % 4]), (17.6, lambda: near(*OVEN, 2.4, 4)), eat(18.8), bed(20.6)]
    if trade in ('mason', 'foreman'): return [(6, site), (9, site), (12, lambda: near(-9.5, 50, 0, 4, face='any', do=SIT)), (13.6, site), (15.6, site), eat(18), bed(20.7)]
    if trade in ('miriam', 'fishmonger', 'grain', 'oil', 'cloth', 'yarn', 'thread', 'pots'):
        n = dict(fishmonger=5, grain=6, oil=3, cloth=7, yarn=2, thread=2, pots=4)[trade]; x = -.5 if i % 2 == 0 else .6
        early = [(5.4, lambda: jetty(1)), (6.8, lambda: behind(n, x))] if trade == 'fishmonger' else [sit(5.3), (6.7, lambda: behind(n, x))]
        return early+[eat(12), bed(12.8), (14.8, lambda: behind(n, x)), (18, lambda: shore(-60)) if trade == 'fishmonger' else (18, h.at), eat(18.9), bed(21)]
    if trade == 'overseer': return [sit(5.5), (6.9, lambda: talk(-94, 32)), (8.6, lambda: talk(-70, 32)), eat(12), bed(12.8), (15, lambda: talk(-80, 34)), eat(18.4), bed(20.8)]
    if trade == 'carter': return [(5.6, h.at), (6.8, lambda: near(-103, 34, 0, 3, face='any')), (9.4, lambda: near(-150, 58, 0, 3, face='any')), eat(12.4), (14.4, lambda: near(-92, 72, 0, 3, face='any')), (16.4, lambda: talk(-80, 43)), eat(18.6), bed(20.8)]
    if trade == 'wine': return [(6.4, h.at), (9, h.door if i % 2 else h.seat), eat(12.6), (14, h.door if i % 2 else h.at), (17, h.at), (19, h.meal), bed(22.2)]
    if trade == 'baker': return [(4.6, lambda: near(*OVEN, 1.5, 2)), (9.8, well), eat(12), bed(12.8), (14.6, lambda: near(*OVEN, 1.5, 2)), eat(18.4), bed(20)]
    if trade == 'carrier': return [(5, well), (6.2, lambda: near(*OVEN, 1.6, 2.6)), (7.6, well), (8.8, lambda: near(-93, 72, 0, 4, face='any')), eat(12), (14, well), (15.2, lambda: near(*OVEN, 1.6, 2.6)), (16.4, well), eat(18.4), bed(20.4)]
    if trade == 'netmaker': return [(5.6, lambda: jetty(3)), (7.6, h.seat), eat(12), (13.4, h.seat), (17, lambda: near(a+25, 10, 0, 5, face='any')), eat(18.8), bed(20.8)]
    if trade == 'gossip': return [(5.7, well), (8, lambda: talk(27, 51)), (9.6, shop), oven(11.4), eat(12.4), sit(13.4), (16.6, well), eat(18.8), bed(20.8)]
    if trade == 'elder': return [(5.7, site), (7, site), eat(12), sit(13.4), (15.4, h.meal), (17, h.door), eat(18.4), bed(20.4)]
    if trade == 'healer': return [(5.2, lambda: field(H_('U7 Shelah'))), (8.4, h.door), eat(12), bed(12.8), (15, lambda: H_('H5 Hannah').at('Cookpot')), (16.8, lambda: near(100, 70, 0, 4, face='any')), eat(18.8), bed(20.8)]
    if trade == 'hannah': return [(0, h.bed)]
    if trade == 'malluch': return [(5.2, lambda: shore(26)), (7.2, lambda: net(20, -2)), eat(12), (13.4, lambda: net(20, -2)), eat(18), bed(20)]
    if trade in ('boatwright', 'yardboy'): return [(5.8, lambda: near(*YARD, 2, 6)), (9, lambda: near(*YARD, 2, 6)), (12, lambda: near(YARD[0]-6, YARD[1]+2, 0, 4, face='any', do=SIT)), (13.6, lambda: near(*YARD, 2, 6)), eat(18), bed(20.6)]
    if trade == 'salter': return [(6, lambda: near(*SHED, 0, 7, face='any')), (9.4, lambda: near(-22, -3.4, 0, 3, face='any')), (12, lambda: near(-30, 3, 0, 5, face='any', do=SIT)), (13.6, lambda: near(-22, -3.4, 0, 3, face='any')), eat(18.4), bed(20.2)]
    if trade == 'avtalion': return [h_ for h_ in (sit(5.8), (7.4, lambda: near(*BOOTH, 2.2, 4.5)), (10, lambda: jetty(1)), eat(12.2), (14.6, lambda: street(-20, 88, 4)), (16, lambda: street(76, 70, 4)), eat(19), bed(21.4))]
    if trade in ('yair', 'levi'): return [(5.7, lambda: near(*BOOTH, .9, 1.6, do=SIT) if trade == 'yair' else near(*BOOTH, 1, 2)), (12.2, lambda: near(*BOOTH, 1.6, 3, do=SIT)), (13.4, lambda: near(*BOOTH, 1, 2)), eat(18.4), bed(21)]
    if trade == 'housekeeper': return [(5.2, h.at), (8, lambda: h.at('Loom')), (11, lambda: h.at('Oven')), eat(12.6), (14.8, shop), (17, lambda: h.at('Oven')), (18.8, h.at), bed(21.6)]
    if trade == 'steward': return [(6, h.at), (7.6, lambda: near(-93, 73, 0, 4, face='any')), (10, lambda: jetty(2)), eat(12.4), (14.4, lambda: talk(-90, 33)), eat(18.8), bed(21.2)]
    if trade == 'nightguard': return [bed(6.8), eat(14.4), sit(16), (18.6, lambda: street(-58, 76, 4)), (22, lambda: street(-90, 73, 4)), (1.5, lambda: street(-58, 76, 4))]
    if trade == 'servant': return [mill(5), (6, well), (7.6, lambda: h.at('Loom')), oven(11), eat(12.8), (14.2, lambda: h.at('Loom')), (16.4, well), oven(17.6), (18.8, h.at), bed(21.4)]
    if trade == 'beggar': return [(6, lambda: near(-146, 57, 0, 3, face='any', do=SIT, seat=0, toward=(-160, 58))), (18.2, h.door), bed(20.2)]
    if trade in ('ropemaker', 'basketmaker', 'carpenter', 'weaver', 'potter'): return [sit(5.8), (7, h.at if trade != 'weaver' else lambda: h.at('Loom')), (9.6, h.seat), eat(12), (13.6, h.at if trade != 'weaver' else lambda: h.at('Loom')), (16, h.door), eat(18.4), bed(20.6)]
    if trade == 'elisheba': return [oven(5), (7.6, lambda: near(100, 72, 0, 4, face='any')), (9.4, well), eat(12), bed(13), (15, h.door), eat(18.4), bed(20)]
    if trade == 'widow': return [sit(5.8), (7, well), (8.6, lambda: field(h)), eat(12), (14.4, h.door), (16.8, lambda: talk(104, 72)), eat(18.6), bed(20.2)]
    if trade == 'oldman': return [sit(6), (7.4, lambda: near(-6, 27, .5, 3, do=SIT)), eat(12.2), (14, lambda: near(-6, 27, .5, 3, do=SIT)), eat(18.4), bed(20)]
    if trade == 'muscle': return [bed(2), (9.4, lambda: talk(-80, 43)), (12.4, lambda: talk(-84, 35)), (15.6, lambda: street(110, 22, 4)), (18, lambda: talk(-80, 43))]
    if trade == 'press': return [(6.4, h.at), (8, lambda: near(-1.6, 155.9, 1.8, 3)), eat(12), (13.8, lambda: near(-1.6, 155.9, 1.8, 3)), (16.4, h.seat), eat(18.4), bed(20.6)]
    if trade == 'kiln': return [(6, lambda: near(112, 82, 1.7, 3)), (9, lambda: near(117, 84, 1.7, 3)), eat(12), (13.6, lambda: near(112, 82, 1.7, 3)), eat(18.4), bed(20.6)]
    if trade == 'tanner': return [(5.6, lambda: near(182, 60, 0, 5, face='any')), (9, lambda: near(182, 60, 0, 5, face='any')), (12, lambda: near(176, 58, 0, 5, face='any', do=SIT)), (13.6, lambda: near(182, 60, 0, 5, face='any')), eat(18.6), bed(20.8)]
    if trade in ('goatherd', 'shepherd'): return [(5.4, lambda: near(40, 150, 0, 9, face='any')), (9, lambda: near(56, 160, 0, 9, face='any')), (12, lambda: near(48, 152, 0, 9, face='any', do=SIT)), (14, lambda: near(36, 162, 0, 9, face='any')), eat(18.8), bed(20.6)]
    if trade == 'centurion': return [(6, h.at), (7.6, site), eat(12), sit(13.6), (16, h.at), eat(18.4), bed(21)]
    if trade == 'cook': return [(5.8, shop), (8, shop), (11, lambda: h.at('Oven')), eat(13), (14.6, lambda: h.at('Oven')), (18.2, h.at), bed(21.2)]
    if trade in ('philon', 'house', 'tutor', 'stable'): return [(5.8, h.at), (8, h.at if trade != 'tutor' else h.seat), (9.8, shop) if trade == 'philon' else (9.8, h.at), eat(12.4), (14, h.seat if trade == 'tutor' else h.at), (16.6, h.door), eat(18.8), bed(21)]
    raise KeyError(trade)


# On the Sabbath, from Friday's sunset to Saturday's, nobody works, and in the morning the town stands before the synagogue. On Mondays and
# Thursdays the farmers and the craftsmen sell in the market.
def holy(h, who, trade, i, stops):
    """Friday's day and the Sabbath's, for somebody whose days are otherwise these."""
    lie = [s for _, s in stops if spots[s][4] == LIE]; bed = lie[-1] if lie else h.bed(); away = [(t, s) for t, s in stops if spots[s][4] == AWAY and t > 12]
    if trade in ('nightguard', 'hannah'): return None, None
    friday = [[0, s] for _, s in away[-1:]]+[q for q in stops if q[0] < 16.1 and spots[q[1]][4] != AWAY]+[[round(16.4+rng.uniform(0, .5), 3), h.seat()], [round(17.8+rng.uniform(0, .2), 3), h.meal()], [round(20.2+rng.uniform(0, .6), 3), bed]]
    pray = trade == 'elder' or not (i % 6 == 5 or trade in ('beggar', 'muscle') or who == 'w' and i % 3 == 2)
    def stand():
        if trade == 'elder': return spot(1.5, 46.2, W.z(1.5, 46.2), yaw(0, 1), STAND)
        return near(-4.5 if who in 'mob' else 7., 51.6, 0, 7.5, face='any', toward=(1.5, 42), clear=.35, where=lambda x, y: 47.6 < y < 55.4)
    late = lambda t: round(t+rng.uniform(-.1, .3), 3)
    rest = [[0, bed], [late(6.6), h.seat()]]+([[late(7.9), stand()], [late(10.7), h.meal()]] if pray else [[late(9), h.door()], [late(11), h.meal()]])+[[late(12.5), bed if who in 'ow' or i % 3 == 0 else h.seat()],
        [late(14.6), play(h, i % 3) if who in 'bg' else h.door() if i % 3 == 0 else talk(*[(20, 52), (-12, 63), (40, 42), (-30, 28), (-60, 40)][i % 5]) if i % 3 == 1 else shore(rng.choice((8, 30, 52, 70, -30, -46)))], [late(17.2), h.meal()]]
    return friday, rest+([list(away[-1])] if away else [[late(20.4), bed]])
def fair(h, who, trade, i, stops):
    """Market days: the farmers and the craftsmen sit by what they have to sell, and others come to look at it."""
    if trade in ('potter', 'basketmaker', 'ropemaker', 'weaver', 'carpenter', 'kiln', 'pots') or trade in ('farmer', 'farmwife') and i % 2 == 0: t0, t1, f = 7, 12, lambda: near(-86, 36, 2, 15, face='any', do=SIT, seat=0, toward=(-86, 32), clear=.4)
    elif trade in ('wife', 'widow', 'oldwife', 'oldman', 'child') and i % 2 == 0: t0, t1, f = 8.6, 11.4, shop
    else: return None
    return [q for q in stops if not t0-.4 < q[0] < t1]+[[round(t0+rng.uniform(0, .5), 3), f()], [round(t1+rng.uniform(0, .3), 3), h.meal()]]


homes = {}
def H_(name): return homes.setdefault(name, Home(name))
WOOL = [(.42, .36, .27), (.34, .27, .18), (.25, .18, .11), (.17, .12, .08), (.38, .31, .24), (.30, .26, .22), (.22, .20, .18)]                       # undyed
DYED = [(.27, .085, .05), (.10, .14, .20), (.29, .20, .07), (.16, .17, .09), (.21, .09, .10), (.13, .19, .19), (.33, .17, .09)]
people, counts, homes_, lights, dropped, more = [], {}, 0, [], [], []
for line in PEOPLE.strip().splitlines():
    num, house, folk = line.split('|'); h = H_(house); homes_ += 1; rich = num in ('W1', 'W2', 'S3', 'S7', 'S8', 'X6', 'H1')
    for one in folk.split():
        name, who, trade = one.split(':'); i = counts.get(trade, 0); counts[trade] = i+1; h.mine = {}; sex, age = who[0], int(who[1:] or 0)
        late = rng.uniform(-.12, .28); stops = [[round(t, 3), f()] for t, f in sorted((((t+late) % 24, f) for t, f in day(trade, h, sex, i)), key=lambda q: q[0])]
        kind = {'m': rng.choice((SALTER, SALTER, COOK, COOK, CLERK)), 'o': rng.choice((SALTER, COOK)), 'f': MIRIAM, 'w': WIDOW, 'b': CLERK, 'g': MIRIAM}[sex]
        kind = dict(Hanan=SALTER, Eleazar=CLERK, Yair=CLERK, Pedaiah=COOK, Phoebus=COOK, Simon=SALTER, Marcellus=CLERK, Joel=CLERK).get(name, kind)
        if sex == 'f' and name in ('Salome', 'Hodesh', 'Achsah', 'Jemima', 'Shua', 'Ahinoam', 'Zillah', 'Serah', 'Hoglah'): kind = WIDOW
        size = .55+.031*age if age else rng.uniform(.96, 1.05)*(1. if sex in 'mf' else .965); pace = (rng.uniform(118, 142) if sex in 'mf' else rng.uniform(82, 100) if sex in 'ow' else rng.uniform(112, 150))
        tunic = rng.choice(DYED if rng.random() < (.75 if rich else .42) else WOOL); veil = rng.choice(DYED+WOOL*2 if sex in 'fg' else WOOL); shade = rng.uniform(.85, 1.18); grey = {'o': rng.uniform(.75, 1), 'w': rng.uniform(.6, 1)}.get(sex, rng.choice((0, 0, 0, .15, .35)) if sex == 'm' else 0)
        # A stop too far off for the time he has is left out, and he goes straight on to the next.
        k = 0
        while k < len(stops) and len(stops) > 2:
            (t0, s0), (t1, s1) = stops[k], stops[(k+1) % len(stops)]; was = spots[stops[k-1][1]]; far = 1.55*math.hypot(spots[s0][0]-was[0], spots[s0][1]-was[1])
            if far/pace*100 > .85*((t1-t0) % 24)*120: stops.pop(k); k = 0; dropped.append(name)
            else: k += 1
        looks = [round(x*shade, 3) for x in tunic]+[round(grey, 2)]+[round(x*rng.uniform(.92, 1.08), 3) for x in veil]+[round(rng.uniform(.78, 1.06), 2)]
        more.append((h, sex, trade, i, stops, pace, h.mine, num))
        people.append(dict(name=name if name != 'child' else "Zabdi's child", work=WORK[trade], house=num, kind=kind, size=round(size, 3), pace=round(pace), side=round(rng.uniform(.15, .75), 2), day=stops, looks=looks))
def fits(day, pace):
    """Without the stops he could not get to in the time."""
    day = sorted(day, key=lambda q: q[0]); k = 0
    while k < len(day) and len(day) > 2:
        (t0, s0), (t1, s1) = day[k], day[(k+1) % len(day)]; was = spots[day[k-1][1]]
        if t0 and W.late(was, spots[s0], pace, ((t1-t0) % 24)*120): day.pop(k); k = 0
        else: k += 1
    return day
# The other days come last, so that they change nothing about this one; on the Sabbath the places of the working day are free.
for p, (h, sex, trade, i, stops, pace, h_mine, num) in zip(people, more):
    h.mine = h_mine; market = fair(h, sex, trade, i, stops)
    if market: p['fair'] = fits(market, pace)
taken[:] = [(spots[s][0], spots[s][1]) for *_, mine, num in more for s in mine.values()]
for p, (h, sex, trade, i, stops, pace, h_mine, num) in sorted(zip(people, more), key=lambda q: q[1][2] != 'elder'):
    h.mine = h_mine; friday, rest = holy(h, sex, trade, i, stops) if num != 'X6' else (None, None)
    if rest: p.update(fri=fits(friday, pace), rest=fits(rest, pace))
for h in H.values():
    for k, up in (('Oven', 38), ('GreatOven', 60), ('Table', 55)):
        for a, b, z, *_ in h.things.get(k, [])[:1]: lights.append([round(a, 2), round(b, 2), round(z+up, 1)])
lights += [[round(a, 2), round(b, 2), round(W.z(a, b)+60, 1)] for a, b in (OVEN,)]
def view(name, hour, eye, at, up=165, aim=120):
    r = [(math.hypot(i, j), eye[0]+i, eye[1]+j) for i in np.arange(-4, 4.1, .4) for j in np.arange(-4, 4.1, .4) if W.ok(eye[0]+i, eye[1]+j) and W.clear(eye[0]+i, eye[1]+j) > .5]; eye = min(r)[1:]
    return [name, hour, *eye, round(W.z(*eye)+up, 1), *at, round((W.z(*at) if W.ok(*at) else W.z(*eye))+aim, 1)]
shades = [(q[1], q[2]) for q in things if q[0].startswith('Awning')]
def inyard(home, hour, name, up=170, aim=50):
    """From across the yard, clear of the awnings, toward where the household eats."""
    h, ring = home.h, home.ring; r = [(abs(math.hypot(a-ring[0], b-ring[1])-4.2)-min(W.clear(a, b), 1.2), a, b) for a, b in (h.spot(x, y) for x in np.arange(-h.X+.8, h.X-.8, .5) for y in np.arange(-h.Y+.8, h.Y-.8, .5))
        if W.ok(a, b) and home.yard(a, b) and all(math.hypot(a-p, b-q) > 2.6 for p, q in shades)]; return view(name, hour, min(r)[1:], ring, up, aim)
views = [view('dawn_jetty', 6.1, (-84.2, 21.5), (-84.2, 8), 175, 110), view('market', 8.3, (-101, 31), (-86, 28.2)), view('market_buyers', 9.2, (-91.5, 30.6), (-86, 26.6), 165, 130), view('well', 6.9, (19.6, 52.2), (24.5, 47), 165, 90),
    view('street', 7.4, (-4, 27), (-36, 24), 165, 130), view('synagogue', 9.4, (-12.5, 56), (1.5, 42), 200, 200), view('oven', 15.4, (-8.8, 62.4), (-14, 58.5), 165, 90), view('fields', 9.6, (-52, 158), (-66, 165), 190, 100),
    inyard(H_('S2 Simon and Andrew'), 12.9, 'midday_meal'), inyard(H_('H1 Zebedee'), 18.95, 'evening_meal'), view('evening_street', 19.1, (-52, 34), (-80, 44), 170, 130), inyard(H_('H1 Zebedee'), 23., 'asleep')]
# Where the night boats lie by day, off the ends of the jetties, and where they fish. The one who reads on the Sabbath.
BOATS = [(-70.2, -7, -190, -95), (-62.2, -7, -110, -135), (33.6, -39, -20, -150), (42, -39, 60, -165), (33.4, -48, 10, -185), (42.2, -48, 130, -140)]
for p in people:
    if p['house'] == 'S3' and p['name'] == 'Yoezer': p['reads'] = True
was = sum(len(p['day']) for p in people)
for p in people: p['day'] = fits(p['day'], p['pace'])
print(was-sum(len(p['day']) for p in people), 'more stops left out of working days')
W.firm(spots, AWAY, LIE)
out = dict(boats=BOATS, spots=spots, lamps=lights, views=views, people=people, wells=sorted({*wells}), buys=sorted({*buys}), catch=sorted({*catch}))
(root/'Unreal/Content/Town/capernaum.json').write_text(json.dumps(out, separators=(',', ':')), encoding='utf-8')
print(homes_, 'households', len(people), 'people', len(spots), 'spots', len(lights), 'lamps; no room at', lost, len(dropped), 'stops left out')
for t in (3, 6, 7.5, 9, 11, 13, 15, 17, 19, 22):
    n = [0]*4
    for p in people:
        s = [x for x in p['day'] if x[0] <= t] or [p['day'][-1]]; n[spots[s[-1][1]][4]] += 1
    if t in (9, 13): print('    at the synagogue', sum(1 for p in people if 'rest' in p for s in [[x for x in p['rest'] if x[0] <= t][-1]] if 44 < spots[s[1]][1] < 62 and -14 < spots[s[1]][0] < 17), 'at the market on its days', sum(1 for p in people for s in [([x for x in p.get('fair', p['day']) if x[0] <= t] or p['day'])[-1]] if math.hypot(spots[s[1]][0]+86, spots[s[1]][1]-32) < 22), 'on others', sum(1 for p in people for s in [([x for x in p['day'] if x[0] <= t] or p['day'])[-1]] if math.hypot(spots[s[1]][0]+86, spots[s[1]][1]-32) < 22))
    print(f'{t:5} stand {n[0]:3} sit {n[1]:3} lie {n[2]:3} away {n[3]:3}')
