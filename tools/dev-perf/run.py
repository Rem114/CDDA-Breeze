"""Exercise the shipping C++ mutation methods with a minimal graph fixture (no game assets)."""
import os
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent
root = here.parents[1]
tu = (root / "src/item_group.cpp").read_text(encoding="utf-8")
units = []
for cls in ("Single_item_creator", "Item_modifier", "Item_group"):
    for name, result in (("remove_item", "bool"), ("replace_items", "void")):
        pos = tu.index(f"{result} {cls}::{name}(")
        end = tu.index("\n}", pos) + 2
        units.append(tu[pos:end])

with tempfile.TemporaryDirectory() as td:
    source = Path(td, "test.cpp")
    source.write_text((here / "check.cpp.in").read_text(encoding="utf-8").replace(
        "// PRODUCTION_METHODS", "\n".join(units)), encoding="utf-8")
    exe = Path(td, "test")
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O2", "-Wall", "-Wextra",
                    "-I", str(root / "src"), str(source), "-o", str(exe)], check=True)
    off = subprocess.run([str(exe)], env={**os.environ, "BREEZE_LOAD_PROFILE": "0"},
                         text=True, capture_output=True, check=True)
    assert "[breeze-perf]" not in off.stderr
    on = subprocess.run([str(exe)], env={**os.environ, "BREEZE_LOAD_PROFILE": "1"},
                        text=True, capture_output=True, check=True)
    assert "[breeze-perf] test | done |" in on.stderr and "test | TOTAL" in on.stderr
    for mode in ("legacy", "map", "recipe", "both", "unrecognized"):
        subprocess.run([str(exe)], env={**os.environ, "BREEZE_DEV_LOAD_PATH": mode},
                       capture_output=True, check=True)
    print(on.stdout, end="")
    print("PASS: phase-two ASCII/Unicode/control/empty guards, separate palettes, "
          "recipe unique/repeated/empty groups, and isolated path switches.")
