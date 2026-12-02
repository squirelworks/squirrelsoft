#!/usr/bin/env python3
"""Build a minimal unsigned MSI from a stage directory (Windows + msilib).

Usage: make_msi.py <stage-dir> <product-name> <version> <outfile.msi>

Needs CPython on Windows with the msilib stdlib (removed in 3.13). Exits 2
when msilib is missing so callers can keep the zip and skip the MSI.
"""
from __future__ import annotations

import os
import sys
import uuid
from itertools import count
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 5:
        print(__doc__.strip(), file=sys.stderr)
        return 2
    stage, product, version, outfile = sys.argv[1:5]
    try:
        import msilib
        from msilib import Directory, Feature, add_data, add_tables, schema, sequence
    except ImportError:
        print("msilib unavailable; skip MSI", file=sys.stderr)
        return 2

    if sys.platform != "win32":
        print("make_msi.py only runs on Windows", file=sys.stderr)
        return 2
    if not os.path.isdir(stage):
        print(f"not a directory: {stage}", file=sys.stderr)
        return 2

    def guid(s: str) -> str:
        return "{" + str(uuid.uuid5(uuid.NAMESPACE_URL, s)).upper() + "}"

    product_code = guid(f"squirrelsoft:{product}:{version}")
    os.makedirs(os.path.dirname(os.path.abspath(outfile)) or ".", exist_ok=True)
    if os.path.exists(outfile):
        os.remove(outfile)

    db = msilib.init_database(
        outfile, schema, product, product_code, version, "SquirrelWorks"
    )
    add_tables(db, sequence)
    # Install into Program Files\SquirrelWorks\<Product>
    add_data(
        db,
        "Property",
        [
            ("UpgradeCode", guid(f"squirrelsoft:{product}:upgrade")),
            ("ALLUSERS", "1"),
            ("ARPURLINFOABOUT", "https://github.com/squirelworks/squirrelsoft"),
        ],
    )

    feature = Feature(db, "DefaultFeature", "Main", "Everything", 0, 1)
    # level 1 cabinet; AbsoluteSource is the stage folder
    cab = msilib.CAB("data")
    stage_path = Path(stage).resolve()
    root = Directory(db, cab, None, str(stage_path), "TARGETDIR", "SourceDir", 0)
    program_folder = "ProgramFiles64Folder" if msilib.Win64 else "ProgramFilesFolder"
    prog = Directory(
        db,
        cab,
        root,
        "",
        program_folder,
        ".",
        0,
    )

    def directory(parent, physical, identifier, name):
        default = f"{parent.make_short(name)}|{name}"
        return Directory(db, cab, parent, physical, identifier, default, 0)

    co = directory(prog, "", "SQUIRRELDIR", "SquirrelWorks")
    install = directory(co, "", "INSTALLDIR", product)
    identifiers = count(1)

    def add_stage(path, target):
        for entry in sorted(path.iterdir()):
            if entry.is_dir() and not entry.is_symlink():
                child = directory(target, entry.name, f"DIR_{next(identifiers)}", entry.name)
                add_stage(entry, child)
            elif entry.is_file():
                relative = entry.relative_to(stage_path).as_posix()
                target.start_component(
                    f"FILE_{next(identifiers)}",
                    feature,
                    0,
                    keyfile=entry.name,
                    uuid=guid(f"squirrelsoft:{product}:file:{relative}"),
                )
                target.add_file(entry.name)

    add_stage(stage_path, install)

    cab.commit(db)
    db.Commit()
    print(outfile)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
