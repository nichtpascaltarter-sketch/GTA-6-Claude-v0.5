"""Decides what of Content/ has to be made anew, and remembers what was made from what. Plain Python without Unreal: the PC
runs it with the engine's own python.exe before and after the editor does the work (Tools/pc/steps/content.ps1).

    build.py prepare --project D:/Borderline --out FOLDER --engine 5.9.0 [--maps Lab,...] [--force]
        writes FOLDER/<map>.json for every map that is out of date and the list of work to FOLDER/work.json, and takes the
        old files of these maps away: a script cannot replace a map that is there
    build.py finish --project D:/Borderline --out FOLDER
        after the editor did all of it: remembers it in .pc/content.json
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "world"))
import worlds  # noqa: E402

BUILDERS = ("assets.py", "maps.py")   # when one of these changes, every map is made anew


def read(path, default):
    return json.loads(path.read_text("utf-8")) if path.is_file() else default


def write(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    half = path.with_name(path.name + ".tmp")
    half.write_text(json.dumps(value, indent=1) + "\n", "utf-8", newline="\n")
    os.replace(half, path)


def old_files(content, name):
    """Everything a map consists of. Its own actors lie in folders of their own next to it."""
    assert re.fullmatch(r"[A-Za-z0-9_]+", name), name
    return [content / "Maps" / (name + ".umap"), content / "Maps" / (name + "_Surfaces"),
            content / "__ExternalActors__" / "Maps" / name, content / "__ExternalObjects__" / "Maps" / name]


def prepare(project, out, engine, maps, force):
    builders = hashlib.sha256(b"".join((HERE / f).read_bytes() for f in BUILDERS) + engine.encode()).hexdigest()
    made = read(project / ".pc" / "content.json", {})
    work, prints = [], {}
    for name in maps:
        data = worlds.MAPS[name]()
        assert data["map"] == "/Game/Maps/" + name, data["map"]
        text = json.dumps(data, sort_keys=True)
        prints[name] = hashlib.sha256((builders + text).encode()).hexdigest()
        there = (project / "Content" / "Maps" / (name + ".umap")).is_file()
        if there and not force and made.get(name) == prints[name]:
            print("%s is up to date" % name)
            continue
        for old in old_files(project / "Content", name):
            if old.is_dir():
                shutil.rmtree(old)
            elif old.exists():
                old.unlink()
        # from now on the map does not count as made until the editor has finished it
        if made.pop(name, None):
            write(project / ".pc" / "content.json", made)
        write(out / (name + ".json"), data)
        work.append({"do": "maps.build", "data": (out / (name + ".json")).as_posix()})
        print("%s will be made: %d things, %d lamps" % (name, len(data["things"]), len(data["lamps"])))
    write(out / "work.json", {"work": work, "prints": prints})


def finish(project, out):
    made = read(project / ".pc" / "content.json", {})
    for name, value in read(out / "work.json", None)["prints"].items():
        if not (project / "Content" / "Maps" / (name + ".umap")).is_file():
            sys.exit("%s.umap is not there" % name)
        made[name] = value
    write(project / ".pc" / "content.json", made)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("what", choices=("prepare", "finish"))
    p.add_argument("--project", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--engine", default="")
    p.add_argument("--maps", default=",".join(worlds.MAPS))
    p.add_argument("--force", action="store_true")
    a = p.parse_args()
    if a.what == "prepare":
        names = [n for n in a.maps.split(",") if n]
        unknown = [n for n in names if n not in worlds.MAPS]
        if unknown:
            sys.exit("no such map: %s; there are %s" % (", ".join(unknown), ", ".join(worlds.MAPS)))
        prepare(a.project, a.out, a.engine, names, a.force)
    else:
        finish(a.project, a.out)


if __name__ == "__main__":
    main()
