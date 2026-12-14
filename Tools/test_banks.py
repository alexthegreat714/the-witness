"""Run the Banks or --fisher standalone C++ test. No editor, UBT or renderer."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def run_suite(stem):
    here = Path(__file__).resolve().parent
    unreal = here.parent / "Unreal"
    source = unreal / "Source/Witness"
    sdk = unreal / "Intermediate/WitnessSDK/HostWin64/Win64"
    # Same toolset and kit as module_link.py. Importing it would also build the game.
    compiler = next((sdk / "VS2022").glob("*/bin/Hostx64/x64/cl.exe"))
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


if __name__ == "__main__":
    run_suite("fisher_test" if "--fisher" in sys.argv else "banks_test")
