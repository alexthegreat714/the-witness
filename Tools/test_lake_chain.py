r"""Play one continuous Lake campaign through the existing end of Act 2.

python Tools/test_lake_chain.py --exe "...\Witness.exe"
python Tools/test_lake_chain.py --editor "...\UnrealEditor-Cmd.exe" --stop-after halfway
python Tools/test_lake_chain.py --kept ".../Saved/SaveGames/witness.json"

The first launch plays three opening missions in succession. Each later launch
uses its predecessor's unmodified save. The engine drives movement and choices
and places the walker near a scheduled offer. This exercises campaign state
and eligibility, not unguided travel between offers. Never use player slots.
"""
import argparse
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time


PROJECT = Path(__file__).resolve().parents[1] / "Unreal"
DEFAULT_EXE = PROJECT / "Saved/Lake/Windows/Witness/Binaries/Win64/Witness.exe"
ROUTE = {
    "opening": None,
    "salt": "Worth Its Salt",
    "taxes": "Death and Taxes",
    "halfway": "Halfway There",
    "heavy": "Heavy Lifting",
    "closed": "Behind Closed Doors",
    "old": "Old Acquaintance",
    "drinks": "Drinks Are on Me",
    "sleeping": "Sleeping Dogs",
    "clean": "Clean House",
    "knock": "A Knock at the Door",
    "night": "One Night Only",
    "harvest": "The Harvest Is Past",
}
FLAGS = {"opening": ["-LakeNight", "-LakeBoth"], "salt": ["-LakeSalt"], "taxes": ["-LakeTaxes"]}
SLOT = Path("Saved/SaveGames/witness.json")
ERRORS = re.compile(r"Fatal error|Assertion failed|NIGHT (?:stuck|chain (?:needs|blocked)|nothing kept|no story|no player)|"
                    r"NIGHT kept at \d+, [\d.]+: 0,|(?:LogTemp|LogInkpot): Error:", re.I)


def require(ok, why):
    if not ok:
        raise ValueError(why)


def read_save(path):
    game = json.loads(path.read_text(encoding="utf-8-sig"))
    require(game["at"] == 4 and 0 <= game["hour"] < 24, "Expected a free-roam town save")
    require(isinstance(game["past"], list) and isinstance(game["journal"], list), "Invalid journal or mission list")
    require(len(game["past"]) == len(set(game["past"])), "Repeated mission in save")
    state = game["remembers"]
    require(state["day"] >= 1 and state["m3_stance"], "Opening choices or calendar missing")
    require(state["act"] == (2 if ROUTE["halfway"] in game["past"] else 1), "Act disagrees with Jordan crossing")
    return game


def verify(key, before, after, log):
    err = ERRORS.search(log)
    if err:
        raise ValueError(log[err.start():].splitlines()[0])
    finished = list(re.finditer(r"NIGHT finished:", log))
    require(len(finished) == (3 if not before else 1), "Expected one finish per mission")
    require(re.search(r"NIGHT kept at 4, [\d.]+: 1,", log[finished[-1].end():]), "No successful save after finishing")
    past = set(after["past"])
    state = after["remembers"]
    if not before:
        require(re.findall(r"NIGHT kept at (\d+), [\d.]+: 1,", log)[:3] == ["2", "3", "4"], "Opening handoff failed")
        require(not past and state["act"] == 1, "Opening produced unexpected prior missions")
    else:
        loaded = re.findall(r"NIGHT chain restored (\d+) missions at ([\d.]+)", log)
        require(len(loaded) == 1 and int(loaded[0][0]) == len(before["past"]) and
                abs(float(loaded[0][1]) - before["hour"]) < .011, "Engine did not load the preceding save")
        require(past == set(before["past"]) | {ROUTE[key]} and ROUTE[key] not in before["past"],
                f"Expected only {ROUTE[key]} to be added to completed missions")
        require(after["journal"][:len(before["journal"])] == before["journal"], "Earlier clues changed")
        require(state["day"] >= before["remembers"]["day"], "Day moved backwards")
        for var in ("m3_stance", "saved_from_boat", "dt_choice", "a2_road"):
            if before["remembers"].get(var):
                require(state.get(var) == before["remembers"][var], f"Lost earlier choice {var}")
        if before.get("informer"):
            require(after["informer"] == before["informer"], "Informer identity changed")
    if ROUTE["taxes"] in past:
        require(state.get("dt_choice"), "Missing convoy choice")
    if ROUTE["night"] in past:
        require(state.get("a2_road"), "Missing Act 2 road")
    if key == "harvest":
        seen = re.search(r"NIGHT the pot holds \d+, Tamar home ([01]), Hanan ([01])", log)
        require(seen and [state["tamar_home"], state["hanan_recovered"]] ==
                [bool(int(x)) for x in seen.groups()], "Final family outcome disagrees with the save")


def run(args):
    program = (args.editor or args.exe or DEFAULT_EXE).resolve()
    require(program.is_file(), f"Executable missing: {program}")
    command = [str(program)]
    if args.editor:
        command += [str(PROJECT / "Witness.uproject"), "/Game/LakeRegion/LakeRegion", "-game"]
    else:
        command += ["/Game/LakeRegion/LakeRegion"]
    command += ["-nullrhi", "-nosound", "-unattended", "-NoSplash", "-NoVSync", "-benchmark", "-fps=20", "-NoP4"]
    source = args.kept.resolve() if args.kept else None
    before = read_save(source) if source else None
    root = (args.out or PROJECT / "Saved/Lake/chain").resolve()
    root.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(dir=root, prefix=datetime.now().strftime("%Y%m%d-%H%M%S-")))
    print("Campaign evidence", out, flush=True)
    report = {"route": [], "status": "started"}

    def record(status, **more):
        report.update(status=status, **more)
        (out / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")

    for i, (key, mission) in enumerate(ROUTE.items()):
        if i > list(ROUTE).index(args.stop_after):
            break
        if before and (not mission or mission in before["past"]):
            continue
        folder = out / f"{i:02d}-{key}"
        slot, session = folder / SLOT, folder / "session.log"
        slot.parent.mkdir(parents=True)
        flags = FLAGS.get(key, ["-LakePlay=" + key])
        if source:
            slot.write_bytes(source.read_bytes())
            flags = ["-LakeChain", *flags]
        cmd = command + flags + ["-UserDir=" + folder.as_posix(), "-abslog=" + session.as_posix()]
        print("Playing", mission or "the three opening missions", flush=True)
        record("running", stage=key)
        start = time.monotonic()
        try:
            with (folder / "console.log").open("wb") as console:
                result = subprocess.run(cmd, cwd=program.parent, timeout=args.timeout, stdout=console,
                                        stderr=subprocess.STDOUT, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            log = session.read_text(encoding="utf-8-sig", errors="replace")
            require(result.returncode == 0, f"Unreal exited with {result.returncode}")
            after = read_save(slot)
            verify(key, before, after, log)
        except (OSError, ValueError, KeyError, TypeError, subprocess.TimeoutExpired) as exc:
            record("failed", error=str(exc))
            raise ValueError(f"{key}: {exc}. See {folder}") from exc
        report["route"].append({"stage": key, "elapsed_s": round(time.monotonic() - start, 2),
                                "save": str(slot), "sha256": hashlib.sha256(slot.read_bytes()).hexdigest(),
                                "past": after["past"], "day": after["remembers"]["day"],
                                "act": after["remembers"]["act"], "clues": len(after["journal"])})
        source, before = slot, after
        print("PASS", key, "save", slot, flush=True)
    require(report["route"], "No unplayed mission before the requested stop")
    record("passed", last_save=str(source), stop_after=args.stop_after)
    print("Verified through", args.stop_after, "report", out / "report.json")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    target = parser.add_mutually_exclusive_group()
    target.add_argument("--exe", type=Path, help="Packaged Witness.exe (default: Unreal/Saved/Lake)")
    target.add_argument("--editor", type=Path, help="UnrealEditor-Cmd.exe or UnrealEditor.exe")
    parser.add_argument("--kept", type=Path, help="Resume a previous isolated town save")
    parser.add_argument("--out", type=Path, help="Parent folder for the unique session")
    parser.add_argument("--stop-after", choices=ROUTE, default="harvest")
    parser.add_argument("--timeout", type=int, default=900, help="Seconds per launch")
    try:
        run(parser.parse_args())
    except (OSError, ValueError, KeyError, TypeError) as error:
        sys.exit(f"FAILED {error}")
