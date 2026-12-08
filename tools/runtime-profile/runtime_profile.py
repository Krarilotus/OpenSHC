"""Build an OpenSHC.dll that runs every finished function in the game at once.

usage: runtime_profile.py [--min PCT] [-j N] [--list-only] [--dest DIR]

Each reimplemented function is measured on its own by reccmp, but nothing runs the finished
ones *together* inside the game. This script builds that DLL:

  1. selects every .cpp under src/OpenSHC whose `// FUNCTION:` addresses are all at PCT
     or better in status/addresses-SHC-3BB0A8C1.txt (default 100.0); a file without any
     `// FUNCTION:` line is left out, since it hooks nothing, and so is one with a function
     too short to take the 5-byte hook jump (none at the time of writing);
  2. drops the files listed in tools/runtime-profile/exclusions.txt, each of which carries
     the reason it cannot be part of the profile;
  3. writes the result to cmake/openshc-sources.txt.local (an existing, different list is
     kept as cmake/openshc-sources.txt.local.before-runtime-profile);
  4. turns every data resolver OFF (see below) and runs
     tools/reimplementation-helper/batch/enable_local_functions.py, which turns the function
     resolver ON for exactly the selected files - so the game's own calls to those addresses
     are patched to jump into the DLL, and calls between two selected functions stay inside it;
  5. builds OpenSHC.dll with tools/reimplementation-helper/batch/build_parallel.py, and with
     --dest copies OpenSHC.dll and OpenSHC.pdb there.

Why the data resolvers must be OFF
----------------------------------
A `MACRO_STRUCT_RESOLVER(T, true, addr)` in src/OpenSHC/Globals gives the DLL its *own*
instance of that global; with `false` the name is bound to the game's object at `addr`
(src/symbols/data.asm). Turning them on is right for reccmp, which needs every global to have
a distinct address, but wrong at runtime: this DLL only replaces a few thousand functions and
the game's own code - everything not reimplemented - keeps reading and writing the original
objects at their original addresses. A reimplemented function using a DLL-side copy would act
on a second, never-initialised copy of the game state, and the two halves of the game would
silently disagree. So for a runtime build the game's data must be the only copy. The flags
are reset to `false` here; never commit them either way.

Afterwards the source list, the flipped .func.hpp files and the reset Globals headers are
left as they are, so the build can be repeated or bisected; restore them with
`git checkout -- src/OpenSHC` and by deleting or replacing cmake/openshc-sources.txt.local.

Bisecting: when the game misbehaves with the DLL, halve cmake/openshc-sources.txt.local,
re-run tools/reimplementation-helper/batch/enable_local_functions.py and
tools/reimplementation-helper/batch/build_parallel.py, and test again; or add the culprit to
exclusions.txt with its reason and re-run this script.

The game must not be needed for anything but the final test: this script never deploys or
starts it.
"""

import argparse
import bisect
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
BATCH = ROOT / "tools" / "reimplementation-helper" / "batch"
STATUS = ROOT / "status" / "addresses-SHC-3BB0A8C1.txt"
EXCLUSIONS = HERE / "exclusions.txt"
SOURCES_LIST = ROOT / "cmake" / "openshc-sources.txt.local"
GLOBALS = ROOT / "src" / "OpenSHC" / "Globals"
DLL_DIR = ROOT / "build-RelWithDebInfo" / "DLL"

FUNCTION_RE = re.compile(r"//\s*FUNCTION:\s*STRONGHOLDCRUSADER\s+(0x[0-9A-Fa-f]+)")
STATUS_RE = re.compile(r"^SHC_3BB0A8C1_(0x[0-9A-Fa-f]+)\s*\|\s*([0-9.]+)%")
DATA_ON_RE = re.compile(r"(MACRO_STRUCT_RESOLVER\(.*?),\s*true\s*,")


def read(path):
    try:
        return path.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        return path.read_text(encoding="latin-1")


def load_status():
    status = {}
    for line in read(STATUS).splitlines():
        m = STATUS_RE.match(line)
        if m:
            status[int(m.group(1), 16)] = float(m.group(2))
    return status


def load_exclusions():
    """{path: reason} from exclusions.txt: `path  # reason`, one per line."""
    excluded = {}
    if not EXCLUSIONS.exists():
        return excluded
    for line in read(EXCLUSIONS).splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        path, _, reason = line.partition("#")
        excluded[path.strip()] = reason.strip() or "no reason given"
    return excluded


def too_short(status, addresses):
    """The addresses whose next known neighbour starts less than 5 bytes later.

    The hook is a 5-byte `jmp` written over the start of the original function
    (src/core/Resolver.cpp), so a shorter function would have the start of whatever
    follows it overwritten too. The status list holds every known function and data
    address, so its next entry is the nearest thing the jump could clobber.
    """
    known = sorted(a for a in status if a >= 0x401000)
    short = []
    for address in addresses:
        i = bisect.bisect_right(known, address)
        if i < len(known) and known[i] - address < 5:
            short.append(address)
    return short


def select(status, minimum):
    """(picked files, files with only some functions there, {file: reason} dropped for safety)"""
    picked, partial, unsafe = [], 0, {}
    for path in sorted(ROOT.joinpath("src", "OpenSHC").rglob("*.cpp")):
        addresses = [int(a, 16) for a in FUNCTION_RE.findall(read(path))]
        if not addresses:
            continue
        name = path.relative_to(ROOT).as_posix()
        if all(status.get(a, 0.0) >= minimum for a in addresses):
            short = too_short(status, addresses)
            if short:
                unsafe[name] = "shorter than the 5-byte hook jump: %s" % ", ".join(
                    "0x%08X" % a for a in short)
            else:
                picked.append(name)
        elif any(status.get(a, 0.0) >= minimum for a in addresses):
            partial += 1
    return picked, partial, unsafe


def data_resolvers_off():
    """Set the flag of every MACRO_STRUCT_RESOLVER in src/OpenSHC/Globals to false."""
    changed = 0
    for header in sorted(GLOBALS.glob("*.hpp")):
        text = read(header)
        new = DATA_ON_RE.sub(r"\1, false,", text)
        if new != text:
            header.write_text(new, encoding="utf-8", newline="\n")
            changed += 1
    left = [h.name for h in GLOBALS.glob("*.hpp") if DATA_ON_RE.search(read(h))]
    if left:
        sys.exit("data resolvers still on in: %s" % ", ".join(left[:5]))
    return changed


def write_list(files):
    text = "".join(f + "\n" for f in files)
    if SOURCES_LIST.exists() and read(SOURCES_LIST) != text:
        backup = SOURCES_LIST.with_name(SOURCES_LIST.name + ".before-runtime-profile")
        shutil.copyfile(SOURCES_LIST, backup)
        print("kept the previous list as %s" % backup.relative_to(ROOT).as_posix())
    SOURCES_LIST.write_text(text, encoding="utf-8", newline="\n")


def run(script, *args):
    return subprocess.run([sys.executable, str(BATCH / script)] + list(args), cwd=str(ROOT)).returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--min", type=float, default=100.0, metavar="PCT",
                        help="lowest match %% every function of a file needs (default 100.0)")
    parser.add_argument("-j", "--jobs", type=int, default=8, help="parallel compiles (default 8)")
    parser.add_argument("--list-only", action="store_true",
                        help="write the source list and flip the resolvers, do not build")
    parser.add_argument("--dest", help="copy OpenSHC.dll and OpenSHC.pdb here after a good build")
    args = parser.parse_args()

    status = load_status()
    picked, partial, unsafe = select(status, args.min)
    for path, reason in sorted(unsafe.items()):
        print("left out %s: %s" % (path, reason))
    excluded = load_exclusions()
    unknown = sorted(set(excluded) - set(picked))
    files = [f for f in picked if f not in excluded]
    print("%d file(s) with every function at >= %.1f%% (%d more have only some there)"
          % (len(picked), args.min, partial))
    print("%d excluded by %s, %d selected" % (len(picked) - len(files),
                                               EXCLUSIONS.relative_to(ROOT).as_posix(), len(files)))
    for path in unknown:
        print("note: excluded file is not selected anyway: %s" % path)

    write_list(files)
    print("data resolvers turned off in %d header(s)" % data_resolvers_off())
    if run("enable_local_functions.py") != 0:
        return 1
    if args.list_only:
        return 0

    result = run("build_parallel.py", "-j", str(args.jobs), "--max", "400")
    if result != 0:
        print("build failed; see build-RelWithDebInfo/batch/build.log, and add the files that "
              "cause it to %s with the reason" % EXCLUSIONS.relative_to(ROOT).as_posix())
        return result
    if args.dest:
        dest = Path(args.dest)
        dest.mkdir(parents=True, exist_ok=True)
        for name in ("OpenSHC.dll", "OpenSHC.pdb"):
            shutil.copy2(DLL_DIR / name, dest / name)
        shutil.copy2(SOURCES_LIST, dest / "openshc-sources.txt")
        print("copied OpenSHC.dll, OpenSHC.pdb and the source list to %s" % dest)
    return 0


if __name__ == "__main__":
    sys.exit(main())
