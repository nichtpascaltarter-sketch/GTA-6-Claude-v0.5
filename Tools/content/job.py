"""The entry point for everything we do inside the Unreal editor. Tools/pc/steps/content.ps1 starts the editor with it:
it does the work that a job file lists, writes down how it went and ends the editor.

The environment variable BL_JOB names the job file:
    {"tools": this folder, "result": a file, "work": [{"do": "maps.build", "data": "C:/.../Lab.json"}, ...]}

The result file is the only proof: a script's failure does not always reach the editor's exit code. A piece of work is a
function that takes its entry of the list. It may be a generator: every `yield` gives the editor one frame, which is what
loading, shader compiling and saving need to go on.
"""
import importlib
import json
import os
import sys
import time
import traceback

import unreal

with open(os.environ["BL_JOB"], encoding="utf-8") as f:
    JOB = json.load(f)
sys.path.insert(0, JOB["tools"])
ROWS = []
STARTED = time.monotonic()


def write(state, problem=""):
    result = {"state": state, "ok": state == "done" and not problem and all(r["ok"] for r in ROWS), "problem": problem,
              "engine": unreal.SystemLibrary.get_engine_version(), "seconds": round(time.monotonic() - STARTED, 1), "rows": ROWS}
    half = JOB["result"] + ".tmp"
    with open(half, "w", encoding="utf-8", newline="\n") as out:
        json.dump(result, out, indent=1)
    os.replace(half, JOB["result"])


def wait_for(done, seconds, what):
    """Gives the editor frames until done() is true."""
    end = time.monotonic() + seconds
    while not done():
        if time.monotonic() > end:
            raise TimeoutError("waited %d s for %s" % (seconds, what))
        yield


def all_work():
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    yield from wait_for(lambda: not registry.is_loading_assets(), 1200, "the list of assets")
    for one in JOB["work"]:
        begun = time.monotonic()
        row = {"do": one["do"], "ok": False, "problem": "", "facts": {}}
        ROWS.append(row)
        write("running")
        unreal.log("Job: %s" % one["do"])
        try:
            module, function = one["do"].rsplit(".", 1)
            made = getattr(importlib.import_module(module), function)(one)
            if hasattr(made, "send"):
                made = yield from made
            row["facts"] = made or {}
            row["ok"] = True
        except Exception:
            row["problem"] = traceback.format_exc(limit=8)
            unreal.log_error("Job: %s failed\n%s" % (one["do"], row["problem"]))
        row["seconds"] = round(time.monotonic() - begun, 1)
        write("running")


WORK = all_work()


def on_tick(_seconds):
    try:
        next(WORK)
        return True
    except StopIteration:
        write("done")
    except BaseException:
        write("done", traceback.format_exc(limit=8))
    unreal.log("Job: over")
    unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    unreal.SystemLibrary.quit_editor()
    return False


write("starting")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
unreal.register_ticker_callback(on_tick, 0.0)
