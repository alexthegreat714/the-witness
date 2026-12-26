"""Offline progression regressions. No forced missions, Unreal launches, or save writes.

This checks the C++ offer graph and continuity contracts against the Ink source.
The geometry test covers the fallen tree, not the full Unreal collision scene.
Run from any directory with python Tools/test_lake_progression.py.
"""
from collections import deque
from math import cos, sin, radians, hypot
from pathlib import Path
import json
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
CPP = ROOT / "Unreal/Source/WitnessLake"
INK = ROOT / "ArtSource/Story"


def read(name):
    return (CPP / (name + ".cpp")).read_text(encoding="utf-8-sig")


def dialogue(name):
    return (INK / (name + ".ink")).read_text(encoding="utf-8-sig")


def gate(body):
    """Parse just the expressions used by LakeOffers. Fail closed on new syntax."""
    if body.startswith("int32 N=0;"):
        keys = set(re.findall(r'TEXT\("([^"]+)"\)', body))
        threshold = int(re.search(r"return N>=(\d+);", body)[1])
        assert "N+=S.Past.Contains(K)" in body and threshold <= len(keys)
        return lambda past, boat: len(keys & past) >= threshold
    conditions = re.fullmatch(r"return (.*);", body)[1].split("&&")
    needed, forbidden = set(), set()
    for term in conditions:
        if term in ("true", "!S.BoatHome()"):
            continue
        found = re.fullmatch(r'(!?)S\.Past\.Contains\(TEXT\("([^"]+)"\)\)', term)
        if not found:
            raise ValueError(f"Unsupported gate {term!r}")
        (forbidden if found[1] else needed).add(found[2])
    return lambda past, boat: needed <= past and not forbidden & past and not (
        boat and "!S.BoatHome()" in conditions)


def offers():
    result = {}
    parts = re.split(r'^\s*\{TEXT\("([^"]+)"\),TEXT\("(\w+)"\),TEXT\("[^"]+"\),', read("LakeOffers"), flags=re.M)
    for i in range(1, len(parts), 3):
        name, key, row = parts[i:i+3]
        act, start, end, visit = (float(s.rstrip("f")) for s in row.split(",")[:4])
        assert start < visit < end, (name, visit)
        body = row.split("[](const ULakeStory& S){", 1)[1].split("},[]()->UClass*", 1)[0]
        result[key] = name, act, gate(body)
    return result


OFFERS = offers()


def available(past, boat):
    act = 2 if OFFERS["halfway"][0] in past else 1
    return {key for key, (name, group, check) in OFFERS.items()
            if name not in past and act == group and check(past, boat)}


def explore(start, boat):
    queue = deque([start])
    seen = {start}
    reached = set()
    while queue:
        past = queue.popleft()
        if OFFERS["harvest"][0] in past:
            continue
        next_keys = available(past, boat)
        if not next_keys:
            raise AssertionError(f"Blocked after {sorted(past)}")
        reached.update(next_keys)
        for key in next_keys:
            following = past | {OFFERS[key][0]}
            if following not in seen:
                seen.add(following)
                queue.append(following)
    return reached, len(seen)


class LakeProgression(unittest.TestCase):
    def test_entry_and_act_one(self):
        for source, actor in [("NightCatch", "AMarketMorning"), ("MarketMorning", "ALastPenny"), ("LastPenny", "ATownDay")]:
            self.assertIn(f"SpawnActorDeferred<{actor}>", read(source))
        town = read("Townsfolk")
        leads = town.split("const FLead Offers[]=", 1)[1].split("struct FPart", 1)[0]
        names = re.findall(r'\{TEXT\("([^"]+)"\),', leads)
        self.assertEqual(len(names), 6)
        for scene, name in zip(["WorthItsSalt", "BetweenTheLines", "LetterOfTheLaw", "NoQuestionsAsked", "OutOfSight", "DeathAndTaxes"], names):
            self.assertIn(f'Past.Add(TEXT("{name}"))', read(scene))
        for required in ["bFirst=LakeAct(*Story)==1", "bFirst&&!bRoad&&Keeps()", 'Story->Is(TEXT("ezra_alive"))',
                         '!Story->Is(TEXT("gave_menahem_tablet"))', 'Deal!=TEXT("sold")&&Deal!=TEXT("run")',
                         "I<5;++I)bBeen|=Story->Past.Contains(Offers[I].Mission)", "bFirst&&bBeen",
                         "O.Act!=Act", "!O.Open(*Story)"]:
            self.assertIn(required, town)
        self.assertIn('Past.Contains(TEXT("Halfway There"))?2:1', read("LakeScene"))
        self.assertIn('Count(TEXT("act"),2)', read("HalfwayThere"))
        self.assertEqual(names[-1], "Death and Taxes")
        for first in names[:3]:
            self.assertFalse(available({first}, False))
            self.assertEqual(available({first, names[-1]}, False), {"halfway"})

    def test_no_dead_ends(self):
        self.assertEqual(len(OFFERS), 15)
        all_reached = set()
        count = 0
        for rescued in (False, True):
            for kept in (False, True) if rescued else (False,):
                for boat in (False, True):
                    past = {"Between the Lines", "Death and Taxes"}
                    if rescued:
                        past.add("Out of Sight")
                    if kept:
                        past.update(("Worth Its Salt", "No Questions Asked"))
                    if boat:
                        past.add("Table for One")
                    reached, states = explore(frozenset(past), boat)
                    count += states
                    self.assertEqual("fair" in reached, not boat)
                    self.assertEqual("nobody" in reached, rescued)
                    self.assertEqual("dry" in reached, kept)
                    self.assertIn("harvest", reached)
                    all_reached.update(reached)
        self.assertEqual(all_reached, set(OFFERS))
        print(f"Checked {count} reachable quest sets across six histories, all 15 main offers reachable.")

    def test_knock_and_informer(self):
        before = {OFFERS[k][0] for k in ("halfway", "heavy", "closed", "old", "drinks", "clean")}
        self.assertNotIn("knock", available(before, True))
        before.add("Two or Three Witnesses")
        self.assertIn("knock", available(before, True))
        before.add("A Knock at the Door")
        self.assertNotIn("night", available(before, True))
        before.add("Sleeping Dogs")
        self.assertIn("night", available(before, True))
        self.assertIn('!S.Past.Contains(TEXT("One Night Only"))', read("LakeTales").split('"Many Hands"', 1)[1].split("ManyHands}", 1)[0])
        story = read("LakeStory")
        for clue in re.findall(r'Entry.StartsWith\(TEXT\("([^"]+)"\)', story):
            self.assertIn(clue, dialogue("sleeping_dogs"))
        for token in ['SetStringField(TEXT("informer"),Informer)', 'TryGetStringField(TEXT("informer"),Informer)',
                      'if(Informer.IsEmpty())Informer=', 'TEXT("kd_zebulun")', 'TEXT("on_informer")',
                      'if(bOverride)Mark(TEXT("natan_hurt"),bInjured)']:
            self.assertIn(token, story)
        self.assertIn("Story->RememberInformer()", read("SleepingDogs"))
        self.assertIn("Informer=Story->Informer", read("OneNightOnly"))
        self.assertIn("Gone.Add(S.ShiphrahInformed()", read("LakeOffers"))
        self.assertIn('mh_choice = "walked_off"', dialogue("many_hands"))
        self.assertIn('Text(TEXT("mh_choice"))==TEXT("walked_off")', story)
        for source in ("You did this to him. You and your extra denarius.", "Who can't walk. Because of you."):
            self.assertIn(source, dialogue("one_night_only"))
            self.assertIn(f'Ready.ReplaceInline(TEXT("{source}")', story)

    def test_boat(self):
        story, night = read("LakeStory"), read("OneNightOnly")
        self.assertIn('Text(TEXT("tf_choice"))==TEXT("blackmail")', story)
        self.assertIn('Mark(TEXT("on_boat_taken"),true)', read("LakeTalesA"))
        self.assertIn('if(Story->BoatHome())Story->Mark(TEXT("on_boat_taken"),true)', read("HarvestIsPast"))
        self.assertIn("BoatHome()?Informs:Harbor", night)
        self.assertEqual(night.count("Enter(AfterRaid)"), 4)
        self.assertNotIn("Enter(Harbor)", night)
        self.assertIn("ChooseChoiceIndex(ChoiceIndices[Index])", story)
        omitted = re.findall(r'Option.Contains\(TEXT\("([^"]+)"\)', story)
        self.assertEqual(len(omitted), 3)
        for script in ("one_night_only", "heavy_lifting"):
            for group in re.split(r'^={1,3} ', dialogue(script), flags=re.M):
                choices = re.findall(r'^[*+] \[(.+)\]', group, re.M)
                if any(any(prefix in option for prefix in omitted) for option in choices):
                    visible = [i for i, option in enumerate(choices) if not any(p in option for p in omitted)]
                    self.assertTrue(visible)
                    if group.startswith("on_evening_talk"):
                        self.assertEqual(choices[visible[-1]], '"When?"')
                        self.assertEqual(visible[-1], 4)

    def test_fallen_tree(self):
        scene = read("HalfwayThere")
        self.assertIn("const FVector Side=Down0(Along(Here),-16)", scene)
        self.assertIn("CarryTime>8&&H.bUse", scene)
        self.assertIn("CarryTime>22", scene)
        self.assertNotIn("Family(0,0)", scene.split("::River(", 1)[1])
        self.assertIn("IsMovingOnGround()?Stood+Dt:0", scene)
        self.assertIn('TEXT("Keep the extra"))?32:48', scene)
        stream = scene.split("Stream0[]=", 1)[1].split(";", 1)[0]
        points = [(float(a), float(b)) for a, b in re.findall(r"\{([\d.]+),([\d.]+)\}", stream)]
        distance = float(re.search(r"Clings=(\d+)", scene)[1])
        for (x, y), (x2, y2) in zip(points[1:], points[2:]):
            length = hypot(x2-x, y2-y)
            if distance < length:
                break
            distance -= length
        dx, dy = (x2-x)/length, (y2-y)/length
        tree = (ROOT / "Tools/capernaum_town.py").read_text(encoding="utf-8")
        tx, ty, heading = map(float, re.search(r"at\('FallenTree', (.*?), (.*?), (.*?),", tree).groups())
        angle = radians(heading)
        def clearance(side):
            a, b = x+dx*distance-dy*side-tx, y+dy*distance+dx*side-ty
            u = a*cos(angle)+b*sin(angle)
            v = b*cos(angle)-a*sin(angle)
            # Conservative circle around the collision box in river_kit.py.
            return hypot(u, v)-4.3
        self.assertLess(clearance(6), 0)  # old westbound route
        self.assertGreater(min(clearance(i/10) for i in range(-160, 13)), 2)

        river = json.loads((ROOT / "ArtSource/LakeRegion/river.json").read_text(encoding="utf-8"))
        profile = list(zip(river["points_game_m"], river["half_width_m"], river["depth_m"]))
        def river_bed(a, b):
            # The river cut before terrain and road blending in lake_region_data.py.
            gap, width, depth = min((hypot(a-p, b-q), w, h) for (p, q), w, h in profile)
            return (gap-width)*.42 if gap >= width else -depth*(1-(gap/width)**2.6)

        # Every assisted landing along the stream must clear the dry-ground threshold.
        for a, b in zip(points[1:], points[2:]):
            length = hypot(b[0]-a[0], b[1]-a[1])
            normal = ((b[1]-a[1])/length, (a[0]-b[0])/length)
            for fraction in (0, .25, .5, .75, 1):
                landing = [p+(q-p)*fraction+n*16 for p, q, n in zip(a, b, normal)]
                self.assertGreater(river_bed(*landing), .2)

        # Simulate carrying Avi away from the trunk under the current at different
        # tick rates. Assumes level-ground walking speed, not capsule simulation.
        jog = float(re.search(r"Jog=(\d+)", read("LakeRegion"))[1])/100
        self.assertIn("Runs(Here)*118*Wet*Dt", scene)
        self.assertIn("Lerp(1.f,.62f,Wet)", scene)
        for fps in (15, 30, 60, 120):
            side, downstream, dry = 1.2, 0., 0.
            for tick in range(fps*8):
                a = x+dx*(distance+downstream)-dy*side
                b = y+dy*(distance+downstream)+dx*side
                bed = river_bed(a, b)
                wet = max(0., min(1., (-bed-.45)/.9))
                side -= jog*(1-.38*wet)/fps
                downstream += 1.18*wet/fps
                dry = dry+1/fps if bed>.2 else 0.
                self.assertGreater(hypot(a-tx, b-ty), 4.3)
                if dry>.35:
                    break
            self.assertGreater(dry, .35, (fps, side, downstream))


if __name__ == "__main__":
    unittest.main(verbosity=2)
