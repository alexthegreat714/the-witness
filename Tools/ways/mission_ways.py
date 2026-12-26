#!/usr/bin/env python3
import json, subprocess, sys, time, threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from collections import deque

ROOM, CORES = threading.Lock(), [[10, 11], [12, 13], [14, 15]]
def judge(text, want):
    if not text.strip():
        return False, "no log"
    lines = text.splitlines()
    # Check for wanted text
    want_line = None
    first, *rest = want.split(', ') if want.startswith('NIGHT finished') else [want]
    for line in lines:
        if first in line and all(r in line for r in rest):
            want_line = line
            break
    if not want_line:
        return False, f"never said: {want}"
    # Check for exit code
    exit_line = None
    for line in lines:
        if line.startswith("exit "):
            exit_line = line
            break
    if not (exit_line or "").startswith("exit 0"):
        return False, exit_line or "no exit line"
    # Check for errors
    for line in lines:
        if any(s in line for s in ("Error:", "Fatal", "out of bounds")):
            if not any(q in line for q in ("the player has no way",)):
                return False, line
    # If we get here, it's a pass
    detail = want_line.split(first, 1)[1].lstrip(": ")
    return True, detail

def run_mission(group, name, args, want, trial, logs_dir):
    log_file = logs_dir / f"{group}_{name}.txt"
    cmd = [sys.executable, '-B', trial, '--dark', *args]
    import psutil
    with ROOM:                             # a game has two cores, an eighth of the processor; the whole PC is to stay under 80%
        while psutil.cpu_percent(6) > 64: time.sleep(4)
    with ROOM: cores = CORES.pop()
    try:
        # On Windows, use BELOW_NORMAL_PRIORITY_CLASS
        if sys.platform == 'win32':
            proc = subprocess.Popen(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS
            )
        else:
            proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

        psutil.Process(proc.pid).cpu_affinity(cores)
        output, _ = proc.communicate(timeout=400)
        text = output.decode('utf-8', errors='replace')
        if not text.strip():               # cut off from outside: the last real result stays, and so does the truth about this one
            print(f"CUT {group}:{name}", flush=True)
            return False
        log_file.write_text(text, encoding='utf-8', errors='replace')

        ok, detail = judge(text, want)
        status = "ok" if ok else "FAIL"
        detail = detail[:220]  # Truncate to 220 chars
        print(f"{status} {group}:{name} {detail}", flush=True)
        return ok
    except subprocess.TimeoutExpired:
        # the game too, or it goes on running and locks the next build
        for child in psutil.Process(proc.pid).children(recursive=True): child.kill()
        proc.kill()
        out = proc.communicate()[0].decode('utf-8', errors='replace')
        log_file.write_text(out + "\nTimeout after 400 seconds", encoding='utf-8')
        print(f"FAIL {group}:{name} timeout", flush=True)
        return False
    except Exception as e:
        log_file.write_text(f"Error: {e}", encoding='utf-8')
        print(f"FAIL {group}:{name} {e}", flush=True)
        return False
    finally: CORES.append(cores)

def main():
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument('what', nargs='*', help='group or run (e.g. "law" or "law:tablet")')
    parser.add_argument('--missing', action='store_true', help='only those with no result newer than the game')
    parser.add_argument('--table', default=str(Path(__file__).parent/'ways.json'), help='JSON table file')
    parser.add_argument('--trial', default=str(Path(__file__).resolve().parents[1]/'lake_trial.py'), help='trial script')
    parser.add_argument('--logs', default=str(Path(__file__).parent/'logs'), help='logs directory')
    args = parser.parse_args()

    # Read the table
    with open(args.table, 'r', encoding='utf-8') as f:
        rows = json.load(f)

    # Filter rows based on what was specified
    if args.what:
        filtered_rows = []
        for row in rows:
            group = row['group']
            name = row['name']
            if group in args.what:
                filtered_rows.append(row)
            elif f"{group}:{name}" in args.what:
                filtered_rows.append(row)
        rows = filtered_rows

    if args.missing:
        game = Path(args.trial).parents[1]/'Unreal/Saved/Lake/Windows/Witness/Content/Paks/Witness-Windows.pak'
        def has(r):
            f = Path(args.logs)/f"{r['group']}_{r['name']}.txt"
            return f.exists() and f.stat().st_size > 0 and f.stat().st_mtime > game.stat().st_mtime
        rows = [r for r in rows if not has(r)]
    # Create logs directory
    logs_dir = Path(args.logs)
    logs_dir.mkdir(exist_ok=True)

    # Run missions with thread pool
    executor = ThreadPoolExecutor(max_workers=3)
    futures = []
    lock = threading.Lock()
    last_start = 0.0

    def submit_job(row):
        nonlocal last_start
        with lock:
            now = time.time()
            if now - last_start < 2.2:
                time.sleep(2.2 - (now - last_start))
            last_start = time.time()

        future = executor.submit(
            run_mission,
            row['group'],
            row['name'],
            row['args'],
            row['want'],
            args.trial,
            logs_dir
        )
        return future

    # Submit all jobs
    for row in rows:
        futures.append(submit_job(row))

    # Collect results
    results = []
    for future in futures:
        results.append(future.result())

    executor.shutdown()

    passed = sum(results)
    total = len(results)
    print(f"{passed} of {total} passed")

    sys.exit(0 if passed == total else 1)

if __name__ == "__main__":
    main()
