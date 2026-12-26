"""Headless free-roam test. Uses an isolated save and in-game actions only.

python Tools/test_lake_life.py --editor <path to UnrealEditor-Cmd.exe>
python Tools/test_lake_life.py --exe <path to Witness.exe>

The test places the pawn on foot at the interaction sites. It checks a real
bed selection, sunrise, clock advance, a study question, buying a meal, and
moving away to end trade. It does not test the journey between landmarks.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile


PROJECT = Path(__file__).resolve().parents[1] / "Unreal"
STEPS = ("woke day 2 at dawn", "clock advanced and study closed before dawn",
         "lesson completed", "meal purchased", "walkaway and save complete")


def verify(log, save):
    error = re.search(r"Fatal error|Assertion failed|LIFE stalled|NIGHT kept at .*?: 0,|LogTemp: Error:", log)
    if error:
        raise ValueError(log[error.start():].splitlines()[0])
    found = re.findall(r"LIFE ([^\r\n]+)", log)
    if found != list(STEPS):
        raise ValueError(f"Missing or out-of-order action. Last steps: {found}")
    if not re.search(r"NIGHT kept at 4, [\d.]+: 1,", log.split("LIFE meal purchased")[-1]):
        raise ValueError("No successful final checkpoint")
    expected = {"at": 4, "health": 60, "strength": 55, "intelligence": 56,
                "studyDay": 2, "mealDay": 2, "restDay": 2}
    for data, fields in ((save, expected), (save["remembers"], {"day": 2, "pot": 1, "purse": 4})):
        for key, value in fields.items():
            if data.get(key) != value:
                raise ValueError(f"{key}: expected {value}, saved {data.get(key)!r}")
    if not (9.8 <= save["hour"] < 10.5 and any("Dt 24:15" in s for s in save["journal"])):
        raise ValueError("Unexpected hour or missing lesson")
    if not save.get("explored") or not {"x", "y", "z", "yaw"} <= save.keys():
        raise ValueError("Missing map or position")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    target = parser.add_mutually_exclusive_group()
    target.add_argument("--exe", type=Path)
    target.add_argument("--editor", type=Path)
    parser.add_argument("--stream-slot", action="store_true", help="Check a disposable streaming slot, without opening network services")
    parser.add_argument("--timeout", type=int, default=300)
    args = parser.parse_args()
    exe = (args.editor or args.exe or PROJECT / "Saved/Lake/Windows/Witness/Binaries/Win64/Witness.exe").resolve()
    if not exe.is_file():
        sys.exit(f"Missing executable: {exe}")
    root = PROJECT / "Saved/Lake/life"
    root.mkdir(exist_ok=True, parents=True)
    folder = Path(tempfile.mkdtemp(dir=root, prefix="life-"))
    session = folder / "session.log"
    cmd = [str(exe)]
    if args.editor:
        cmd += [str(PROJECT / "Witness.uproject")]
    if args.editor:
        cmd += ["/Game/LakeRegion/LakeRegion", "-game"]
    slot = folder / "Saved/SaveGames/witness.json"
    if args.stream_slot:
        cmd += ["-WitnessStream", "-WitnessSlot=" + "c0de" * 16]
        # Deliberately invalid personal and second-guest fixtures. Neither may change.
        alternate = slot.parent / "LakeStream" / ("abcd" * 16) / "witness.json"
        alternate.parent.mkdir(parents=True)
        for path in (slot, alternate):
            path.write_bytes(b"untouched")
    cmd += ["-LakeLife", "-LakeMission=4", "-unattended", "-nullrhi", "-benchmark", "-fps=20",
            "-nosound", "-NoSplash", "-NoP4", "-UserDir=" + folder.as_posix(), "-abslog=" + session.as_posix()]
    print("Evidence", folder, flush=True)
    with (folder / "console.log").open("wb") as console:
        subprocess.run(cmd, check=True, cwd=exe.parent, stdout=console, stderr=subprocess.STDOUT,
                       creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=args.timeout)
    log = session.read_text(encoding="utf-8-sig", errors="replace")
    if "LoadMap: /Game/LakeRegion/LakeRegion" not in log:
        raise ValueError("Incorrect default map")
    if args.stream_slot:
        for path in (slot, alternate):
            if path.read_bytes() != b"untouched":
                raise ValueError("Unrelated test save overwritten")
        slot = slot.parent / "LakeStream" / ("c0de" * 16) / "witness.json"
    save = json.loads(slot.read_text(encoding="utf-8-sig"))
    verify(log, save)
    print("PASS", ", ".join(STEPS))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, OSError, subprocess.SubprocessError) as exc:
        sys.exit(f"FAILED {exc}")
