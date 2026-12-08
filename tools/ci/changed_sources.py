"""Write the build list for a CI compile check: the .cpp files a change touches.

usage: changed_sources.py BASE [HEAD] [--out FILE] [--shard I/N]
       changed_sources.py --all [--out FILE] [--shard I/N]

Writes one repository-relative path per line to FILE (default
cmake/openshc-sources.txt.local, which CMakeLists.txt prefers over the committed
empty list), and prints `count=N` as its last line so a workflow can append it to
$GITHUB_OUTPUT.

A file is selected when

  * it is a .cpp under src/OpenSHC that was added or modified between BASE and HEAD, or
  * it includes, directly or through other headers, a header under src/ that changed.

Include resolution follows the two spellings the tree uses: relative to the including
file (`#include "../UnitsState.func.hpp"`) and relative to src/
(`#include "OpenSHC/Map/Units/UnitsState.hpp"`). A change to src/precomp reaches every
file through the precompiled header, which is force-included rather than #included, so
it selects everything.

--all selects every .cpp under src/OpenSHC.

--shard I/N keeps every N-th file of the sorted selection starting at the I-th (1-based),
so N parallel CI jobs can each compile a disjoint part. Taking every N-th file rather
than a contiguous block spreads each folder's files, and so their compile cost, over
all the shards. The whole selection is then reported as `total=`, this shard's part as `count=`.

Needs no game files and no compiler, only git and the checkout.
"""

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "src"
OPENSHC = SRC / "OpenSHC"
PRECOMP = SRC / "precomp"
INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
HEADER_SUFFIXES = (".h", ".hpp", ".hxx", ".inl")


def rel(path):
    return path.relative_to(ROOT).as_posix()


def all_sources():
    return sorted(rel(p) for p in OPENSHC.rglob("*.cpp"))


def changed_files(base, head):
    out = subprocess.run(["git", "diff", "--name-only", "--diff-filter=d", base, head],
                         cwd=str(ROOT), check=True, capture_output=True, text=True).stdout
    return [line.strip() for line in out.splitlines() if line.strip()]


def read(path):
    try:
        return path.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        return path.read_text(encoding="latin-1")


def includes_of(path):
    """The files under src/ that `path` #includes, as repository-relative paths."""
    found = []
    for name in INCLUDE_RE.findall(read(path)):
        for candidate in (path.parent / name, SRC / name):
            candidate = Path(os.path.normpath(str(candidate)))
            if candidate.is_file():
                try:
                    found.append(rel(candidate))
                except ValueError:  # outside the repository
                    pass
                break
    return found


def dependents(headers):
    """Every .cpp under src/OpenSHC that reaches one of `headers` through #include."""
    reverse = {}
    files = [p for p in SRC.rglob("*") if p.suffix in HEADER_SUFFIXES or p.suffix == ".cpp"]
    for path in files:
        for inc in includes_of(path):
            reverse.setdefault(inc, set()).add(rel(path))
    seen, todo = set(), list(headers)
    while todo:
        header = todo.pop()
        for user in reverse.get(header, ()):
            if user not in seen:
                seen.add(user)
                todo.append(user)
    return sorted(f for f in seen if f.startswith("src/OpenSHC/") and f.endswith(".cpp"))


def select(changed):
    if any(f.startswith("src/precomp/") for f in changed):
        return all_sources()
    picked = {f for f in changed if f.startswith("src/OpenSHC/") and f.endswith(".cpp")}
    headers = [f for f in changed if f.startswith("src/") and f.endswith(HEADER_SUFFIXES)]
    if headers:
        picked.update(dependents(headers))
    return sorted(f for f in picked if (ROOT / f).is_file())


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("base", nargs="?", help="commit to diff against")
    parser.add_argument("head", nargs="?", default="HEAD")
    parser.add_argument("--all", action="store_true", help="every .cpp under src/OpenSHC")
    parser.add_argument("--out", default=str(ROOT / "cmake" / "openshc-sources.txt.local"))
    parser.add_argument("--shard", default="1/1", help="I/N: keep the I-th of N slices (1-based)")
    args = parser.parse_args()
    if not args.all and not args.base:
        parser.error("give BASE or --all")
    m = re.fullmatch(r"(\d+)/(\d+)", args.shard)
    if not m or not 1 <= int(m.group(1)) <= int(m.group(2)):
        parser.error("--shard must be I/N with 1 <= I <= N")
    index, shards = int(m.group(1)), int(m.group(2))

    selected = all_sources() if args.all else select(changed_files(args.base, args.head))
    files = selected[index - 1::shards]
    with open(args.out, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("".join(f + "\n" for f in files))
    for f in files[:50]:
        print(f)
    if len(files) > 50:
        print("... and %d more" % (len(files) - 50))
    print("total=%d" % len(selected))
    print("count=%d" % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
