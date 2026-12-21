"""Run a standalone C++ rules test, e.g. --sleep. No editor, UBT or renderer."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def run_suite(stem, source_dir=None):
    here = Path(__file__).resolve().parent
    unreal = here.parent / "Unreal"
    if source_dir is not None:
        here = Path(source_dir).resolve()
    source = unreal / "Source/Witness"
    sdk = Path(os.environ.get("UE_SDKS_ROOT") or unreal / "Intermediate/WitnessSDK") / "HostWin64/Win64"
    # Same toolset and kit as module_link.py. Importing it would also build the game.
    compiler = next((sdk / "VS2022").glob("*/bin/Hostx64/x64/cl.exe"), None)
    # Standard x64 Native Tools prompt works without the optional AutoSDK.
    if compiler is None:
        import shutil
        if not shutil.which("cl.exe") or not os.environ.get("INCLUDE"):
            raise SystemExit("Open an x64 Native Tools Command Prompt or set UE_SDKS_ROOT to your AutoSDK.")
        with tempfile.TemporaryDirectory(prefix="witness-banks-") as tmp:
            subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/utf-8", "/EHsc", "/W4",
                            "/MT", "/Od", "/I" + str(source), str(here / f"{stem}.cpp")],
                           cwd=tmp, check=True, timeout=90)
            subprocess.run([str(Path(tmp) / f"{stem}.exe")], cwd=tmp, check=True, timeout=60)
        return
    vc = compiler.parents[3]
    win = sdk / "Windows Kits/10"
    version = "10.0.22621.0"
    include = win / "Include" / version
    libs = win / "Lib" / version
    env = os.environ.copy()
    env["PATH"] = os.pathsep.join([str(compiler.parent), str(win / "bin" / version / "x64"),
                                   "C:/Windows/System32", "C:/Windows"])
    env["INCLUDE"] = os.pathsep.join(map(str, [vc / "include", include / "ucrt",
                                               include / "shared", include / "um"]))
    env["LIB"] = os.pathsep.join(map(str, [vc / "lib/x64", libs / "ucrt/x64", libs / "um/x64"]))
    with tempfile.TemporaryDirectory(prefix="witness-banks-") as tmp:
        args = [str(compiler), "/nologo", "/std:c++20", "/utf-8", "/EHsc", "/W4",
                "/MT", "/Od", "/c", "/I" + str(source), str(here / f"{stem}.cpp")]
        linker = compiler.with_name("link.exe")
        for cmd in [args, [str(linker), "/nologo", "/MANIFEST:NO", f"{stem}.obj"],
                    [str(Path(tmp) / f"{stem}.exe")]]:
            print("Running", Path(cmd[0]).name, flush=True)
            subprocess.run(cmd, cwd=tmp, env=env, check=True, timeout=60)


def test_banks():
    run_suite("banks_test")


def test_origins():
    run_suite("origins_test")


def test_sleep():
    run_suite("sleep_test")


def test_atlas_save():
    run_suite("atlas_save_test")


def test_traits():
    run_suite("traits_test")


def test_resident_turn():
    run_suite("resident_turn_test")


if __name__ == "__main__":
    suites={"--fisher": "fisher_test", "--origins": "origins_test", "--experience": "experience_test", "--street": "street_test", "--time": "time_test", "--sleep": "sleep_test", "--atlas": "atlas_save_test"}
    suites["--traits"] = "traits_test"
    suites["--turn"] = "resident_turn_test"
    run_suite(next((stem for option,stem in suites.items() if option in sys.argv), "banks_test"))
