"""Everyone who lives in the five other towns, from the storyboard's lists of households (ArtSource/Story/homes.txt), and what they do all day.

Usage: python towns_people.py [town ...]. Needs the town's walking map: lake_trial.py --town --dark -LakeWalkMap=all, copied to Unreal/Content/Town.
Writes Unreal/Content/Town/<town>.json, in the same form as Capernaum's.
"""
import ast, json, math, random, sys
import numpy as np
import capernaum_people_houses as Q
from capernaum_people_houses import Walk, House, to_town, inside, C, S, root
import capernaum_plan_kit as P

STAND, SIT, LIE, AWAY = range(4)
SALTER, MIRIAM, WIDOW, COOK, CLERK = range(5)
source = (root/'Tools/capernaum_people.py').read_text(encoding='utf-8')
WANT = {'yaw', 'spot', 'apart', 'near', 'Home', 'WOOL', 'DYED'}
SHARED = compile(ast.Module([n for n in ast.parse(source).body if getattr(n, 'name', None) in WANT or isinstance(n, ast.Assign) and getattr(n.targets[0], 'id', None) in WANT], []), 'capernaum_people', 'exec')

# People with a part of their own, who would be in two places at once.
OMIT = dict(magdala='Hyrcanus Dan Avner Zabud Hosea Baruch Eli Mariam Azaliah Shobai', tiberias='Antipas Glaphyros Kallisto Noa Lucius Dositheos Asklepiades Theron Igal Sheva Chloe Adva Menekrates Philippos',
            bethsaida='Hanameel Gaddi Hupham Mibsam Shimshai Raamiah Philotas Ulla Uri Philip', hippos='Kleon Glaukos Zabdas Timoleon Bacchios Lemuel Zimri Gidon Pallu Korinna Demetrios', chorazin='Ishmael Nadab Shaphat Mira Bezalel Amram Lysias Zadok Shamma')
# Those whose talk is overheard, in the pairs that the story gives them.
TELL = dict(magdala=['Jether Theodosia', 'Hashum Jashub', 'Shelesh'], tiberias=['Jeiel Rebekah', 'Machir Gilead', 'Theudas Theophila', 'Hazelelponi Sheshan', 'Ziza Prima', 'Elzabad Isidora'], bethsaida=['Jamlech Lucilla', 'Zebina Sabbatis', 'Zabbai Bathshua', 'Kassia Ethni'],
            hippos=['Polemon Nysa', 'Sosibios Ianthe', 'Taimu Nanaia', 'Hezekiel Sabbataia'], chorazin=['Jehallel Olympias', 'Jeriah Hagar', 'Uriel Theodote', "Noadiah Bela'el", 'Malkah Medad'])
# Where the town comes together, where its men work, and which of its things stand for which trade.
SQUARE = dict(magdala=(-873, -284), tiberias=(-966, -966), bethsaida=(818, 122), hippos=(210, -1749), chorazin=(155, 426))
# Who keeps the Sabbath, by the start of the household's number, and in front of what they stand in the morning. In the other houses it is a day like any other.
KEEPS = dict(magdala=('', 'Synagogue'), chorazin=('', None), tiberias=('H3 H7 C1 C2 C4 C5 L1 L4 L5 L6 L7 D X1 X3', 'Prayer house'), bethsaida=('T3 H L X1 X2 X3', None), hippos=('J H1 H2', 'J1 Lemuel'))
WORK = dict(elder='elder', rich='', scribe='scribe', fisher='fisherman', boatman='boatman', salter='salter', seller='trader', maker='craftsman', laborer='day laborer', farmer='farmer', herder='goatherd', wine='wine seller', guard='guard', dyer='dyer', mason='stonecutter', servant='servant',
            cook='cook', bath='bath keeper', healer='healer', idle='')
# What a trader sells, as Capernaum's do. In turn, for those of whom the list does not say.
SELLS = ['cloth trader', 'oil seller', 'grain dealer', 'potter', 'fishmonger', 'thread seller', 'baker']


def people_of(t):
    text = (root/'ArtSource/Story/homes.txt').read_text(encoding='utf-8'); part = text.split(f'[{t}]')[1].split('\n[')[0]
    return [l.split('|') for l in part.strip().splitlines() if '|' in l]


def make(t):
    P.use(t); g = globals(); rng = g['rng'] = random.Random(sum(map(ord, t))); W = g['W'] = Walk(root/f'Unreal/Content/Town/{t}.walk')
    spots, taken, lost = [], [], []; g.update(spots=spots, taken=taken, lost=lost)
    d = json.load(open(root/f'Unreal/Saved/LakeRegion/{t}.json')); placed = json.load(open(root/f'Unreal/Saved/Capernaum/{t}.json'))['places']
    things = [(k, *to_town(p[0], p[1]), p[2], p[3]) for k, v in placed.items() for p in v if k not in ('Stones0', 'Stones1', 'Stones2', 'Weeds', 'Gravel0', 'Gravel1', 'Gravel2')]
    inner = [q for q in things if q[0] in ('Stool', 'PlankSeat', 'Bench', 'MatReed', 'MatRed', 'MatBlue', 'Bed', 'Oven', 'GreatOven', 'Mill', 'Mortar', 'Loom', 'Table', 'Cookpot')]
    g['H'] = H = {h['name']: House(h, inner) for h in d['houses']}; exec(SHARED, g); near, spot, yaw, Home = g['near'], g['spot'], g['yaw'], g['Home']
    square = SQUARE[t]
    def of(*kinds): return [q for q in things if q[0] in kinds]
    def reach(q, r=1.6): return any(W.ok(q[1]+r*math.cos(u), q[2]+r*math.sin(u)) for u in np.arange(0, 6.3, .4))
    groups = {k: [q for q in of(*v) if reach(q)] for k, v in dict(
        salter=('Vat0', 'Vat1', 'SaltHeap'), nets=('NetHeap', 'NetRack', 'FishRack'), boats=('Jetty', 'Mooring'), dyer=('DyeVatBlue', 'DyeVatRed', 'DyeVatPurple', 'DyedCloth'), mason=('CutBlocks', 'Blocks', 'Drum', 'Scaffold'), herder=('Pen',), farmer=('Olive0', 'Olive1', 'Vine0', 'Vine1', 'StrawHeap', 'Sledge', 'Winepress'),
        bath=('Pool', 'HotPool', 'RitualBath'), guard=('GateArch', 'GateTower', 'ArmsRack', 'Standard'), shop=('ShopFront',), stall=('Stall',), well=('Well',), oven=('GreatOven', 'Oven'), pray=('Altar', 'Statue1', 'Bench'), cart=('Cart', 'Sacks')).items()}
    wells, buys, catch = [], [], []
    def kept(n, by): by.append(n); return n
    def by(kind, lo=.8, hi=2.4, do=STAND, close=None, face='in', seat=None):
        """Beside one of the things of a kind: near to where he lives if that is given."""
        q = groups.get(kind) or groups['well']
        if close: q = sorted(q, key=lambda q: math.hypot(q[1]-close[0], q[2]-close[1]))[:12]
        q = rng.choice(q); return kept(near(q[1], q[2], lo, hi, do=do, face=face, seat=seat), wells if kind == 'well' else catch if kind in ('boats', 'nets') else [])
    def meet(r=9): return near(square[0]+rng.uniform(-r, r), square[1]+rng.uniform(-r, r), 0, 2.5, face='any', toward=square)
    def talk(at): return near(*at, .8, 1.3)
    corners = [(square[0]+rng.uniform(-16, 16), square[1]+rng.uniform(-16, 16)) for _ in range(5)]
    free = list(groups['stall'])+[q for q in groups['shop'] if rng.random() < .5]; keeps = {}
    def behind(name):
        """A trader keeps one stall, or stands in front of one shop."""
        if name not in keeps:
            if not free: return meet()
            q = free.pop(0); u = math.radians(q[4]); wx, wy = -math.sin(u), math.cos(u); da, db = wx*C-wy*S, -wx*S-wy*C; e = 1.3 if q[0] == 'Stall' else -1.6
            p = min(((q[1]-da*(e+i)+j*db, q[2]-db*(e+i)-j*da) for i in (0, .3, .6) for j in (0, .4, -.4, .8, -.8)), key=lambda p: (not W.ok(*p), not g['apart'](*p)))
            keeps[name] = spot(*p, W.z(*p), yaw(da, db), STAND) if W.ok(*p) else near(q[1], q[2], 1, 2.2, face='out')
        return keeps[name]
    def buy():
        q = rng.choice(groups['stall']+groups['shop'] or groups['well']); return kept(near(q[1], q[2], 1.2, 2.3, clear=.3), buys)
    away = []
    def out(at):
        """Down to the boats, and out for the night."""
        q = min(groups['boats'], key=lambda q: math.hypot(q[1]-at[0], q[2]-at[1])) if groups['boats'] else None; n = near(q[1], q[2], .3, 2, face='any') if q else spot(*at, 0, 0, STAND, room=0)
        return spot(spots[n][0], spots[n][1], 0, 0, AWAY)

    def day(trade, h, who, i, name):
        a, b = h.h.spot(0, 0); bed = lambda t: (t, h.bed); eat = lambda t: (t, h.meal); sit = lambda t: (t, h.seat); at = lambda t, *k: (t, lambda: h.at(*k)); home = (a, b)
        if who in 'bg' and i % 5 != 4: return [sit(6.2), (7.4, lambda: near(*rng.choice(corners), .9, 2.4)), (9.7, buy if i % 3 == 0 else lambda: near(*rng.choice(corners), .9, 2.4)), eat(12.4), (13.4, lambda: near(*rng.choice(corners), .9, 2.4)), (15.6, lambda: by('well')), eat(18.3), bed(20.2)]
        if who == 'w': return [at(5.4, 'Mill', 'Mortar'), (7, lambda: by('well', 1.4, 2.6)), (8.6, h.door), at(11.4, 'Oven', 'Cookpot'), eat(12.6), bed(13.4), (15, h.door), (16.8, meet), eat(18.5), bed(20.4)]
        if who in 'fg' and trade == 'wife':
            return [at(5.1, 'Mill', 'Mortar'), (6.2, lambda: by('well', 1.4, 2.6)), (7.4+i % 3*.7, buy), (9.8, lambda: talk(rng.choice(corners))) if i % 2 else at(9.8, 'Loom'), at(11.4, 'Oven', 'Cookpot'), eat(12.5), at(14, 'Loom') if i % 3 else (14, meet), (16.2, lambda: by('well', 1.4, 2.6)) if i % 2 else (16, h.door), at(17.3, 'Oven', 'Cookpot'), eat(18.5), bed(20.8)]
        if trade in ('fisher', 'boatman'): return [(5.4, lambda: by('boats', .3, 1.6, face='any')), (7.4, lambda: by('nets', 1.1, 2, SIT)), (10.6, meet if i % 2 else lambda: by('nets', 1.1, 2)), eat(12), bed(13), (15.4, lambda: by('nets', 1.1, 2, SIT)), eat(18), (19.7, lambda: out(home)) if i % 2 else bed(20.8)]
        if trade in ('salter', 'dyer', 'mason', 'bath', 'herder'): return [(5.6, lambda: by(trade, 1, 2.4)), (8.8, lambda: by(trade, 1, 2.4)), (12, lambda: by(trade, 1.6, 3.4, SIT)), (13.4, lambda: by(trade, 1, 2.4)), (17.2, meet) if i % 2 else (17.2, h.door), eat(18.6), bed(20.6)]
        if trade == 'farmer': return [eat(4.9), (5.8, lambda: by('farmer', .8, 2, close=home)), (8.8, lambda: by('farmer', .8, 2, close=home)), eat(12), (14, lambda: by('farmer', .8, 2, close=home)), (17, meet if i % 2 else h.door), eat(18.5), bed(20.4)]
        if trade in ('seller', 'healer'): return [sit(5.6), (6.8, lambda: behind(name)), eat(12), bed(12.9), (14.6, lambda: behind(name)), eat(18.7), bed(21)]
        if trade == 'maker': return [sit(5.8), at(7, 'Table', 'Loom', 'Mortar'), sit(9.6), eat(12), at(13.6, 'Table', 'Loom', 'Mortar'), (16.4, meet), eat(18.5), bed(20.7)]
        if trade == 'laborer': return [(5.3, meet), (7.2, lambda: by('cart', .9, 2)), (9.8, lambda: by(rng.choice(('mason', 'salter', 'cart', 'boats')), .9, 2.2)), (12.2, lambda: near(*square, 3, 14, do=SIT)), (13.6, lambda: by('cart', .9, 2)), (17, meet), eat(18.8), bed(20.8)]
        if trade == 'wine': return [at(6.4, 'Table'), (9, h.door if i % 2 else h.seat), eat(12.6), (14, h.door), at(16.6, 'Table'), eat(19), bed(22.2)]
        if trade == 'guard': return [(k+rng.uniform(0, .4), lambda: by('guard', 1.2, 4, face='out')) for k in (5.6, 8.4, 11, 13.8, 16.4)]+[eat(19), bed(21.6)]
        if trade in ('servant', 'cook'): return [at(5.2, 'Mill', 'Mortar'), (6.6, lambda: by('well', 1.4, 2.6)), (8.2, buy), at(10.8, 'Oven', 'Cookpot'), eat(12.8), at(14.2, 'Loom', 'Table'), (16.4, lambda: by('well', 1.4, 2.6)), at(17.6, 'Oven', 'Cookpot'), eat(19), bed(21.4)]
        if trade in ('elder', 'scribe', 'rich'): return [sit(5.8), (7.6, meet), (9.6, lambda: by('pray', .9, 2.6, face='any') if i % 2 else meet()), eat(12), bed(12.9), (15, lambda: talk(rng.choice(corners))), (17, h.door), eat(18.6), bed(20.8)]
        return [sit(6), (8, lambda: near(*square, 4, 15, do=SIT, face='in')), eat(12.2), bed(13), (15, h.door), eat(18.4), bed(20.2)]

    rows = people_of(t); named = {h['name'].split()[0]: h['name'] for h in d['houses']}; spare = [h for h in d['houses'] if h['name'].startswith('House ')]; homes, people, counts, dropped, nobody = {}, [], {}, [], []
    tellers = {}
    for k, pair in enumerate(TELL[t]):
        x, y = square[0]+7*math.cos(k*2.4), square[1]+7*math.sin(k*2.4)
        for n in pair.split(): tellers[n] = (x, y)
    omit = set(OMIT[t].split()); more = []; holds, before = KEEPS[t]; holds = holds.split()
    front = None
    if before in H: q = H[before]; e = q.spot(q.gate+1.7, q.Y+1.1); d = q.spot(q.gate, q.Y); front = (3*e[0]-2*d[0], 3*e[1]-2*d[1]), d
    def holy(h, who, does, i, stops):
        """Friday's day and the Sabbath's, for somebody whose days are otherwise these."""
        late = lambda u: round(u+rng.uniform(-.1, .3), 3); lie = [s for _, s in stops if spots[s][4] == LIE]; bed = lie[-1] if lie else h.bed(); away = [(u, s) for u, s in stops if spots[s][4] == AWAY and u > 12]
        friday = [[0, s] for _, s in away[-1:]]+[q for q in stops if q[0] < 16.1 and spots[q[1]][4] != AWAY]+[[late(16.5), h.seat()], [late(17.8), h.meal()], [late(20.2), bed]]
        at, to = front or (square, h.h.spot(0, 0)); pray = [[late(7.9), near(*at, 0, 7.5, face='any', toward=to, clear=.35, where=lambda x, y: W.line(x, y, *at))], [late(10.7), h.meal()]] if i % 5 != 4 else [[late(9), h.door()], [late(11), h.meal()]]
        rest = [[0, bed], [late(6.6), h.seat()]]+pray+[[late(12.5), bed if who in 'ow' or i % 3 == 0 else h.seat()], [late(14.6), h.door() if i % 3 == 0 else talk(rng.choice(corners)) if i % 3 == 1 else meet()], [late(17.2), h.meal()]]
        return friday, rest+([list(away[-1])] if away else [[late(20.4), bed]])
    def fair(h, who, does, i, stops):
        """Market days: the farmers and the craftsmen sit by what they have to sell, and others come to look at it."""
        if does in ('farmer', 'maker', 'herder') and i % 2 == 0: u0, u1, f = 7, 12, lambda: near(square[0]+rng.uniform(-9, 9), square[1]+rng.uniform(-9, 9), 0, 3, face='any', do=SIT, seat=0, toward=square)
        elif (does in ('wife', 'child', 'idle') or who == 'w') and i % 2 == 0: u0, u1, f = 8.6, 11.4, buy
        else: return None
        return [q for q in stops if not u0-.4 < q[0] < u1]+[[late0(u0), f()], [late0(u1), h.meal()]]
    late0 = lambda u: round(u+rng.uniform(0, .4), 3)
    def fits(day, pace):
        """Without the stops he could not get to in the time."""
        day = sorted(day, key=lambda q: q[0]); k = 0
        while k < len(day) and len(day) > 2:
            (t0, s0), (t1, s1) = day[k], day[(k+1) % len(day)]; was = spots[day[k-1][1]]
            if t0 and W.late(was, spots[s0], pace, ((t1-t0) % 24)*120): day.pop(k); k = 0
            else: k += 1
        return day
    for num, folk, trade in rows:
        if num in named: house = named[num]
        elif spare: house = min(spare, key=lambda h: (h['quarter'] != num[0], h['name']))['name']; spare = [h for h in spare if h['name'] != house]
        else: nobody.append(num); continue
        h = homes.setdefault(house, Home(house)); rich = trade in ('rich', 'elder')
        for n, one in enumerate(folk.split()):
            name, sex = one.split(':')
            if name in omit: continue
            does = trade if n == 0 or (sex == 'm' and trade not in ('elder', 'scribe', 'wine', 'rich')) else 'servant' if trade == 'servant' else 'wife' if sex == 'f' else 'laborer' if sex == 'm' else 'child'
            i = counts.get(does, 0); counts[does] = i+1; h.mine = {}; late = rng.uniform(-.12, .28)
            plan = day(does, h, sex, i, num)
            if name in tellers:
                at = tellers[name]; plan = [q for q in plan if not (8 <= q[0] < 10.4 or 16.4 <= q[0] < 19.6)]+[(8.2, lambda at=at: near(*at, .7, 1.1)), (10.4, h.seat), (16.5, lambda at=at: near(*at, .7, 1.1)), (19.6, h.meal)]
            stops = [[round(u, 3), f()] for u, f in sorted((((u+late) % 24, f) for u, f in plan), key=lambda q: q[0])]
            kind = {'m': rng.choice((SALTER, SALTER, COOK, COOK, CLERK)), 'o': rng.choice((SALTER, COOK)), 'f': rng.choice((MIRIAM, MIRIAM, WIDOW)), 'w': WIDOW, 'b': CLERK, 'g': MIRIAM}[sex]
            size = rng.uniform(.80, .93) if sex in 'bg' else rng.uniform(.96, 1.05)*(1. if sex in 'mf' else .965); pace = rng.uniform(118, 142) if sex in 'mf' else rng.uniform(82, 100) if sex in 'ow' else rng.uniform(112, 150)
            tunic = rng.choice(g['DYED'] if rng.random() < (.78 if rich else .60 if t in ('tiberias', 'hippos') else .42) else g['WOOL']); veil = rng.choice(g['DYED']+g['WOOL']*2 if sex in 'fg' else g['WOOL']); shade = rng.uniform(.85, 1.18)
            grey = {'o': rng.uniform(.75, 1), 'w': rng.uniform(.6, 1)}.get(sex, rng.choice((0, 0, 0, .15, .35)) if sex == 'm' else 0); k = 0
            while k < len(stops) and len(stops) > 2:
                (t0, s0), (t1, s1) = stops[k], stops[(k+1) % len(stops)]; was = spots[stops[k-1][1]]; far = 1.7*math.hypot(spots[s0][0]-was[0], spots[s0][1]-was[1])
                if far/pace*100 > .85*((t1-t0) % 24)*120: stops.pop(k); k = 0; dropped.append(name)
                else: k += 1
            looks = [round(x*shade, 3) for x in tunic]+[round(grey, 2)]+[round(x*rng.uniform(.92, 1.08), 3) for x in veil]+[round(rng.uniform(.78, 1.06), 2)]
            work = WORK.get(does, '') if sex in 'mo' or n == 0 else ''
            if does == 'seller' and n == 0: work = SELLS[counts['seller'] % len(SELLS)]
            q = dict(name=name, work=work, house=f'{t} {num}', kind=kind, size=round(size, 3), pace=round(pace), side=round(rng.uniform(.15, .75), 2), day=stops, looks=looks)
            if name in tellers: q['tells'] = True
            people.append(q); more.append((h, sex, does, i, stops, pace, h.mine, num))
    for p, (h, sex, does, i, stops, pace, mine, num) in zip(people, more):
        h.mine = mine; market = fair(h, sex, does, i, stops)
        if market and t != 'hippos': p['fair'] = fits(market, pace)
    taken[:] = [(spots[s][0], spots[s][1]) for *_, mine, num in more for s in mine.values()]
    for p, (h, sex, does, i, stops, pace, mine, num) in zip(people, more):
        h.mine = mine
        if does != 'guard' and (not holds or any(num == k or not k[1:] and num[0] == k for k in holds)): friday, rest = holy(h, sex, does, i, stops); p.update(fri=fits(friday, pace), rest=fits(rest, pace))
    reads = next((q for q in zip(people, more) if 'rest' in q[0] and q[1][2] == 'elder'), None) or next((q for q in zip(people, more) if 'rest' in q[0] and q[1][1] == 'o'), None)
    if reads:
        reads, its = reads[0], reads[1][0]
        at, to = front or (square, its.h.spot(0, 0)); s = near(at[0]*.55+to[0]*.45, at[1]*.55+to[1]*.45, 0, 2.5, face='any', toward=at, clear=.3); reads['reads'] = True
        reads['rest'] = [q for q in reads['rest'] if not 7 < q[0] < 11.5]+[[7.9, s]]; reads['rest'].sort(key=lambda q: q[0])
    lights = [[round(q[1], 2), round(q[2], 2), round(q[3]+dict(Oven=38, GreatOven=60).get(q[0], 55), 1)] for h in homes.values() for k in ('Oven', 'Table') for q in [(k, *z) for z in h.h.things.get(k, [])[:1]]]
    W.firm(spots, AWAY, LIE)
    json.dump(dict(spots=spots, lamps=lights, views=[], people=people, wells=sorted({*wells}), buys=sorted({*buys}), catch=sorted({*catch})), open(root/f'Unreal/Content/Town/{t}.json', 'w', encoding='utf-8'), separators=(',', ':'))
    missing = [n for n in tellers if n not in [p['name'] for p in people]]
    print(t, len(homes), 'households', len(people), 'people', len(spots), 'spots', len(lights), 'lamps; no room at', len(lost), lost[:6], len(dropped), 'stops left out; no house for', nobody, '; not found:', missing, sum('rest' in p for p in people), 'keep the Sabbath,', sum('fair' in p for p in people), 'come to market', {k: len(v) for k, v in groups.items()})
    for u in (6.5, 9, 13, 16, 18, 21):
        n = [0]*4
        for p in people: s = [x for x in p['day'] if x[0] <= u] or [p['day'][-1]]; n[spots[s[-1][1]][4]] += 1
        print(f'   {u:5} stand {n[0]:3} sit {n[1]:3} lie {n[2]:3} away {n[3]:3}')


if __name__ == '__main__':
    for t in sys.argv[1:] or SQUARE: make(t)
