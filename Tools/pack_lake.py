"""Create a local portable Win64 archive, excluding all player data and traces."""
from pathlib import Path
import zipfile
import hashlib
import sys

root = Path(__file__).resolve().parents[1]
stage = root / "Unreal/Saved/Lake/Windows"
binary = Path("Witness/Binaries/Win64/Witness.exe")
pak = Path("Witness/Content/Paks/Witness-Windows.pak")
out = root / "Captures/LakePrimary"
out.mkdir(parents=True, exist_ok=True)
target = out / "The-Witness-Lake-Windows.zip"
partial = target.with_suffix(".partial")

def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

if digest(stage / binary) != digest(root / "Unreal/Binaries/Win64/Witness.exe"):
    sys.exit("The executable in the stage needs updating.")
if (stage / pak).stat().st_size < 100_000_000:
    sys.exit("No cooked content in this stage.")
paths = [Path("Witness.exe"), binary, pak, Path("NOTICES.txt")]
for tree in ["Engine", "Witness/Binaries"]:
    for f in sorted((stage / tree).rglob("*")):
        rel = f.relative_to(stage)
        if not f.is_file() or rel in paths:
            continue
        if set(s.lower() for s in rel.parts) & {"saved", "intermediate", "logs", "source", ".git"}:
            continue
        if f.suffix.lower() in {".dll", ".bin", ".cur"} or (f.match("VkLayer_*.json") and tree == "Engine"):
            paths.append(rel)
        elif rel.as_posix() == "Engine/Config/StagedBuild_Witness.ini" and not f.read_text(encoding="utf-8-sig").strip():
            paths.append(rel)
        else:
            sys.exit(f"Review before including {rel}")
with zipfile.ZipFile(partial, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=1) as z:
    for rel in paths:
        z.write(stage / rel, "The Witness/" + rel.as_posix(), compress_type=zipfile.ZIP_STORED if rel == pak else None)
    z.write(root / "LAKE.md", "The Witness/Start here.txt")
    for rel, name in [
        ("Plugins/Inkpot/LICENSE", "Inkpot"),
        ("Plugins/Inkpot/Source/InkPlusPlus/LICENSE.txt", "InkPlusPlus"),
        ("Plugins/Inkpot/Source/Inkpot/LICENSE.txt", "InkpotRuntime"),
        ("Plugins/Inkpot/Source/InkpotEditor/LICENSE.txt", "InkpotEditor"),
        ("Content/Lettering/Kalam-OFL.txt", "Kalam"),
        ("Content/Lettering/LICENSE.txt", "SourceSerif4"),
    ]:
        z.write(root / "Unreal" / rel, f"The Witness/Licenses/{name}.txt")
with zipfile.ZipFile(partial) as z:
    bad = z.testzip()
    if bad or len(z.namelist()) != len(paths)+1:
        sys.exit(f"Archive failed verification {bad}")
partial.replace(target)
print(target, target.stat().st_size, digest(target))
