"""Time one build of OpenSHC.dll: every object compile, the link, and (on Windows) CPU time and peak memory.

usage:
  build_timing.py run [-j N] [--clean] [--no-configure] [--no-link] [--tag TAG] [--out FILE.json] [--top N] [filter...]
  build_timing.py show FILE.json [--top N]
  build_timing.py compare A.json B.json [--top N]

`run` does what build_parallel.py does - configure with the RelWithDebInfo preset, build the precompiled header,
compile every out-of-date object of the OpenSHC.dll target -j at a time with the same commands, then link through
build_quiet.py - and records how long each step took. It reuses build_parallel.py's job list (read from build.make
and flags.make), so the objects are compiled exactly as there; build_parallel.py itself is not changed.

--clean deletes, after configuring, every object of the target (the .obj and .obj.d of each source, the PCH and its
object, the compile PDB vc80.pdb) and the linked OpenSHC.dll/.pdb/.lib/.exp, so every object is compiled. Without it
only out-of-date objects are compiled and the JSON says `"clean": false`: a timing of an incremental build says
little about the tree.

Reads
  build-RelWithDebInfo/CMakeFiles/OpenSHC.dll.dir/build.make, flags.make    the object rules (via build_parallel.py)
  build-RelWithDebInfo/function-visibility-units/unit_NNN.cpp               a wrapper's #included members
  build-RelWithDebInfo/CMakeCache.txt                                       OPENSHC_* cache options, for the record
Writes
  FILE.json (default build-RelWithDebInfo/batch/build_timing.json): the summary and one record per object:
    obj, source, kind (pch | unit | single), members (files in a wrapper, else 1), lines (source lines of the members),
    start/end (seconds from the start of the compile step), wall, cpu (user + kernel seconds of the compile's process
    tree), peak_mb (peak committed memory of its largest process), ok.
  The summary: configure, pch, compile wall (first compile start to last end), compile wall sum, compile cpu sum,
  -j, the longest object, the tail (how long the last object ran alone after the one before it finished), link-step
  wall (build_quiet.py: nmake's check, the .asm, leftover compiles, link), the link.exe process itself (its wall and
  peak memory), and what ran before and after link.exe inside that step.

CPU time and peak memory come from a Windows job object per compile (and one for the link step): each compile is
started suspended, put into its own job, and resumed, so the job's accounting covers cmake's dep-file wrapper and the
cl.exe it starts. The peak is the largest committed memory of one process in the job (cl.exe; MSVC 14.00 is 32 bit,
so C1060 comes near 2 GB, or 4 GB on a 64-bit Windows since the compiler is large-address aware). Off Windows (wine)
only wall times are recorded.

`show` prints the summary and the --top longest objects of a JSON; `compare` prints two summaries side by side and
the objects whose wall time differs most.

The objects are started in build_parallel.py's order (sorted by object path), so the wrappers
(CMakeFiles/OpenSHC.dll.dir/function-visibility-units/...) start before the single files. Like the other batch tools,
run it from anywhere: common chdirs to the repository root; pass absolute paths for --out.
"""

import argparse
import datetime
import json
import os
import re
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import build_parallel as bp
import common
from common import BUILD_DIR, TMP, kill_pdb_server, win_cmd

WINDOWS = os.name == "nt"
UNIT_RE = re.compile(r"function-visibility-units/(unit_\d+\.cpp)\.obj$")
INCLUDE_RE = re.compile(r'^#include "([^"]+\.cpp)"', re.M)

# ---------------------------------------------------------------- Windows job objects

if WINDOWS:
    import ctypes
    from ctypes import wintypes as W

    _k32 = ctypes.WinDLL("kernel32", use_last_error=True)
    _ntdll = ctypes.WinDLL("ntdll")
    _k32.CreateJobObjectW.restype = W.HANDLE
    _k32.OpenProcess.restype = W.HANDLE
    CREATE_SUSPENDED = 0x4
    PROCESS_ALL = 0x1F0FFF
    PROCESS_QUERY_LIMITED = 0x1000
    PROCESS_VM_READ = 0x0010

    class _IoCounters(ctypes.Structure):
        _fields_ = [(n, ctypes.c_ulonglong) for n in (
            "ReadOperationCount", "WriteOperationCount", "OtherOperationCount",
            "ReadTransferCount", "WriteTransferCount", "OtherTransferCount")]

    class _BasicLimit(ctypes.Structure):
        _fields_ = [("PerProcessUserTimeLimit", ctypes.c_longlong), ("PerJobUserTimeLimit", ctypes.c_longlong),
                    ("LimitFlags", W.DWORD), ("MinimumWorkingSetSize", ctypes.c_size_t),
                    ("MaximumWorkingSetSize", ctypes.c_size_t), ("ActiveProcessLimit", W.DWORD),
                    ("Affinity", ctypes.c_size_t), ("PriorityClass", W.DWORD), ("SchedulingClass", W.DWORD)]

    class _ExtLimit(ctypes.Structure):
        _fields_ = [("Basic", _BasicLimit), ("Io", _IoCounters), ("ProcessMemoryLimit", ctypes.c_size_t),
                    ("JobMemoryLimit", ctypes.c_size_t), ("PeakProcessMemoryUsed", ctypes.c_size_t),
                    ("PeakJobMemoryUsed", ctypes.c_size_t)]

    class _BasicAcct(ctypes.Structure):
        _fields_ = [("TotalUserTime", ctypes.c_longlong), ("TotalKernelTime", ctypes.c_longlong),
                    ("ThisPeriodTotalUserTime", ctypes.c_longlong), ("ThisPeriodTotalKernelTime", ctypes.c_longlong),
                    ("TotalPageFaultCount", W.DWORD), ("TotalProcesses", W.DWORD), ("ActiveProcesses", W.DWORD),
                    ("TotalTerminatedProcesses", W.DWORD)]

    class _PidList(ctypes.Structure):
        _fields_ = [("NumberOfAssignedProcesses", W.DWORD), ("NumberOfProcessIdsInList", W.DWORD),
                    ("ProcessIdList", ctypes.c_size_t * 512)]

    class _MemCounters(ctypes.Structure):
        _fields_ = [("cb", W.DWORD), ("PageFaultCount", W.DWORD), ("PeakWorkingSetSize", ctypes.c_size_t),
                    ("WorkingSetSize", ctypes.c_size_t), ("QuotaPeakPagedPoolUsage", ctypes.c_size_t),
                    ("QuotaPagedPoolUsage", ctypes.c_size_t), ("QuotaPeakNonPagedPoolUsage", ctypes.c_size_t),
                    ("QuotaNonPagedPoolUsage", ctypes.c_size_t), ("PagefileUsage", ctypes.c_size_t),
                    ("PeakPagefileUsage", ctypes.c_size_t)]

    _psapi = ctypes.WinDLL("psapi")


class Tracked(object):
    """A process tree in a job object of its own (Windows); elsewhere just the process."""

    def __init__(self, argv, **kwargs):
        self.job = None
        if WINDOWS:
            self.job = _k32.CreateJobObjectW(None, None)
            kwargs["creationflags"] = kwargs.get("creationflags", 0) | CREATE_SUSPENDED
        self.proc = subprocess.Popen(argv, **kwargs)
        if WINDOWS:
            handle = _k32.OpenProcess(PROCESS_ALL, False, self.proc.pid)
            _k32.AssignProcessToJobObject(W.HANDLE(self.job), W.HANDLE(handle))
            _ntdll.NtResumeProcess(W.HANDLE(handle))
            _k32.CloseHandle(W.HANDLE(handle))

    def wait(self):
        return self.proc.wait()

    def pids(self):
        if not WINDOWS:
            return []
        info = _PidList()
        _k32.QueryInformationJobObject(W.HANDLE(self.job), 3, ctypes.byref(info), ctypes.sizeof(info), None)
        return list(info.ProcessIdList[:info.NumberOfProcessIdsInList])

    def accounting(self):
        """(cpu seconds, peak MB of one process), None for both off Windows."""
        if not WINDOWS:
            return None, None
        ext, acct = _ExtLimit(), _BasicAcct()
        _k32.QueryInformationJobObject(W.HANDLE(self.job), 9, ctypes.byref(ext), ctypes.sizeof(ext), None)
        _k32.QueryInformationJobObject(W.HANDLE(self.job), 1, ctypes.byref(acct), ctypes.sizeof(acct), None)
        return (acct.TotalUserTime + acct.TotalKernelTime) / 1e7, ext.PeakProcessMemoryUsed / 2.0 ** 20

    def close(self):
        if WINDOWS and self.job:
            _k32.CloseHandle(W.HANDLE(self.job))
            self.job = None


def _filetime(ft):
    return (ft.dwHighDateTime << 32 | ft.dwLowDateTime) / 1e7


class ProcessWatcher(threading.Thread):
    """Polls a Tracked tree for processes with the given image names and keeps a handle on each, so their creation and
    exit times and peak memory can be read after they exit (Windows only)."""

    def __init__(self, tracked, names, interval=0.25):
        threading.Thread.__init__(self)
        self.daemon = True
        self.tracked, self.names, self.interval = tracked, set(n.lower() for n in names), interval
        self.seen = {}  # pid -> [name, handle, peak commit bytes]
        self.stop = threading.Event()

    def _image_name(self, handle):
        buf = ctypes.create_unicode_buffer(1024)
        size = W.DWORD(1024)
        if _k32.QueryFullProcessImageNameW(W.HANDLE(handle), 0, buf, ctypes.byref(size)):
            return os.path.basename(buf.value).lower()
        return None

    def _peak_commit(self, handle):
        mc = _MemCounters()
        mc.cb = ctypes.sizeof(mc)
        if _psapi.GetProcessMemoryInfo(W.HANDLE(handle), ctypes.byref(mc), mc.cb):
            return mc.PeakPagefileUsage
        return 0

    def run(self):
        while not self.stop.is_set():
            for pid in self.tracked.pids():
                if pid in self.seen:
                    rec = self.seen[pid]
                    if rec[1]:
                        rec[2] = max(rec[2], self._peak_commit(rec[1]))
                    continue
                handle = _k32.OpenProcess(PROCESS_QUERY_LIMITED | PROCESS_VM_READ, False, pid)
                name = self._image_name(handle) if handle else None
                if name in self.names:
                    self.seen[pid] = [name, handle, self._peak_commit(handle)]
                else:
                    self.seen[pid] = [name, None, 0]
                    if handle:
                        _k32.CloseHandle(W.HANDLE(handle))
            self.stop.wait(self.interval)

    def processes(self):
        """[{name, start, end, wall, peak_mb}] (start/end as Unix seconds)."""
        out = []
        epoch_offset = 11644473600.0  # FILETIME counts from 1601
        for pid, (name, handle, peak) in sorted(self.seen.items()):
            if not handle:
                continue
            c, e, k, u = W.FILETIME(), W.FILETIME(), W.FILETIME(), W.FILETIME()
            _k32.GetProcessTimes(W.HANDLE(handle), ctypes.byref(c), ctypes.byref(e), ctypes.byref(k), ctypes.byref(u))
            peak = max(peak, self._peak_commit(handle))
            start, end = _filetime(c) - epoch_offset, _filetime(e) - epoch_offset
            out.append({"name": name, "start": start, "end": end if end > start else None,
                        "wall": round(end - start, 2) if end > start else None,
                        "cpu": round(_filetime(k) + _filetime(u), 2), "peak_mb": round(peak / 2.0 ** 20, 1)})
            _k32.CloseHandle(W.HANDLE(handle))
        return out


# ---------------------------------------------------------------- one build

def describe(job):
    """kind, members, lines and a readable source for one object."""
    m = UNIT_RE.search(job.obj)
    if m:
        wrapper = BUILD_DIR / "function-visibility-units" / m.group(1)
        members = INCLUDE_RE.findall(common.read_text(wrapper)) if wrapper.exists() else []
        lines = 0
        for path in members:
            try:
                lines += common.read_text(Path(path)).count("\n")
            except OSError:
                pass
        return "unit", "function-visibility-units/" + m.group(1), len(members), lines
    if job.obj.endswith("cmake_pch.cxx.obj"):
        return "pch", "cmake_pch.cxx", 0, 0
    lines = 0
    if job.source:
        try:
            lines = common.read_text(common.ROOT / job.source).count("\n")
        except OSError:
            pass
    return "single", job.source or job.obj, 1, lines


def timed_compile(job, env, t0):
    """Compile one object like build_parallel.run_job, in a job object of its own; returns its record."""
    start = time.time()
    out_path = TMP / ("timing_%d_%d.out" % (os.getpid(), threading.get_ident()))
    with open(out_path, "w+b") as out:
        tracked = Tracked(job.argv, stdout=out, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, env=env,
                          cwd=str(BUILD_DIR))
        code = tracked.wait()
        end = time.time()
        cpu, peak = tracked.accounting()
        tracked.close()
        out.seek(0)
        job.output = out.read().decode("utf-8", "replace")
    job.ok = code == 0 and not re.search(r" error [A-Z]+\d|fatal error", job.output)
    kind, source, members, lines = describe(job)
    return {"obj": job.obj, "source": source, "kind": kind, "members": members, "lines": lines,
            "start": round(start - t0, 2), "end": round(end - t0, 2), "wall": round(end - start, 2),
            "cpu": None if cpu is None else round(cpu, 2), "peak_mb": None if peak is None else round(peak, 1),
            "ok": job.ok}


def clean(pch, jobs):
    removed = 0
    for job in [pch] + jobs:
        for suffix in ("", ".d"):
            path = BUILD_DIR / (job.obj + suffix)
            if path.exists():
                path.unlink()
                removed += 1
    target = bp.TARGET_DIR
    for path in [target / "cmake_pch.cxx.pch"] + sorted(target.glob("vc*.pdb")) + [
            BUILD_DIR / "DLL" / ("OpenSHC." + ext) for ext in ("dll", "pdb", "lib", "exp", "ilk")]:
        if path.exists():
            path.unlink()
            removed += 1
    return removed


def cache_options():
    out = {}
    cache = BUILD_DIR / "CMakeCache.txt"
    if cache.exists():
        for line in common.read_text(cache).splitlines():
            m = re.match(r"^(OPENSHC_\w+):\w+=(.*)$", line)
            if m:
                out[m.group(1)] = m.group(2)
    return out


def git_head():
    r = subprocess.run(["git", "rev-parse", "HEAD"], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    return r.stdout.decode().strip()


def run(args):
    record = {"tag": args.tag, "date": datetime.datetime.now().isoformat(timespec="seconds"), "head": git_head(),
              "jobs": args.jobs or (os.cpu_count() or 1), "clean": bool(args.clean), "windows": WINDOWS}
    t_begin = time.time()
    if not args.no_configure:
        print("configuring with preset %s" % bp.PRESET, file=sys.stderr)
        t = time.time()
        configure = subprocess.run(win_cmd(r".\cmakew", "--preset", bp.PRESET), stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, env=bp.preset_environment())
        record["configure"] = round(time.time() - t, 1)
        if configure.returncode:
            sys.stdout.write(configure.stdout.decode("utf-8", "replace")[-4000:])
            print("BUILD_FAIL")
            return 1
    record["options"] = cache_options()
    pch, jobs = bp.read_jobs()
    if args.filter:
        wanted = [f.replace("\\", "/") for f in args.filter]
        jobs = [j for j in jobs if any(f in j.obj for f in wanted)]
        record["filter"] = wanted
    if args.clean:
        n = clean(pch, jobs)
        print("clean: removed %d file(s)" % n, file=sys.stderr)
    env = bp.preset_environment()
    jobcount = record["jobs"]
    kill_pdb_server()  # start with no PDB server of an earlier build holding the compile PDB

    objects, failed = [], []
    t0 = time.time()
    if bp.out_of_date(pch):
        print("building the precompiled header", file=sys.stderr)
        rec = timed_compile(pch, env, t0)
        objects.append(rec)
        record["pch"] = rec["wall"]
        if not rec["ok"]:
            failed.append(pch)
        else:
            os.utime(bp.TARGET_DIR / "cmake_pch.cxx.pch", None)  # see build_parallel.py
    stale = [j for j in jobs if bp.out_of_date(j)] if not failed else []
    record["objects_total"] = len(jobs)
    record["objects_compiled"] = len(stale)
    t1 = time.time()
    if stale:
        print("compiling %d of %d object(s), %d at a time" % (len(stale), len(jobs), jobcount), file=sys.stderr)
        done = [0]
        lock = threading.Lock()

        def one(job):
            rec = timed_compile(job, env, t1)
            with lock:
                done[0] += 1
                if done[0] % 100 == 0 or done[0] == len(stale):
                    print("  [%d/%d] %.0f s" % (done[0], len(stale), time.time() - t1), file=sys.stderr)
            return job, rec

        with ThreadPoolExecutor(max_workers=jobcount) as pool:
            for job, rec in pool.map(one, stale):
                objects.append(rec)
                if not rec["ok"]:
                    failed.append(job)
    compile_wall = time.time() - t1
    compiled = [o for o in objects if o["kind"] != "pch"]
    record["compile_wall"] = round(compile_wall, 1)
    record["compile_wall_sum"] = round(sum(o["wall"] for o in compiled), 1)
    if WINDOWS:
        record["compile_cpu_sum"] = round(sum(o["cpu"] or 0 for o in compiled), 1)
        record["compile_peak_mb"] = max([o["peak_mb"] or 0 for o in compiled] or [0])
    if compiled:
        longest = max(compiled, key=lambda o: o["wall"])
        record["longest"] = {"source": longest["source"], "wall": longest["wall"], "members": longest["members"]}
        ends = sorted(o["end"] for o in compiled)
        record["tail"] = round(ends[-1] - ends[-2], 1) if len(ends) > 1 else ends[-1]
        record["parallel_use"] = round(record["compile_wall_sum"] / (compile_wall * jobcount), 3)
    record["units"] = sum(1 for o in compiled if o["kind"] == "unit")
    record["unit_members"] = sum(o["members"] for o in compiled if o["kind"] == "unit")
    record["singles"] = sum(1 for o in compiled if o["kind"] == "single")
    record["failed"] = [j.name for j in failed]

    if failed:
        log = TMP / "build_timing_failed.log"
        with open(log, "w", encoding="utf-8") as out:
            for job in failed:
                out.write("=== %s\n%s\n" % (job.name, job.output))
        print("%d object(s) failed to compile (full output: %s)" % (len(failed), log), file=sys.stderr)
        for job in failed[:10]:
            for line in job.output.splitlines():
                if re.search(r" error [A-Z]+\d|fatal error", line):
                    print("  " + re.sub(r"^.*src.OpenSHC.", "", line))
        record["result"] = "BUILD_FAIL (compile)"
    elif not args.no_link:
        print("linking through build_quiet.py", file=sys.stderr)
        t2 = time.time()
        log_path = TMP / "build_timing_link.out"
        with open(log_path, "w+b") as out:
            tracked = Tracked([sys.executable, str(bp.HERE / "build_quiet.py")], stdout=out,
                              stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
            watcher = ProcessWatcher(tracked, ["link.exe", "cl.exe", "ml.exe"]) if WINDOWS else None
            if watcher:
                watcher.start()
            code = tracked.wait()
            t3 = time.time()
            if watcher:
                watcher.stop.set()
                watcher.join()
            cpu, peak = tracked.accounting()
            tracked.close()
            out.seek(0)
            text = out.read().decode("utf-8", "replace")
        record["link_step_wall"] = round(t3 - t2, 1)
        record["result"] = "BUILD_OK" if code == 0 and "BUILD_OK" in text else "BUILD_FAIL (link step)"
        if record["result"] != "BUILD_OK":
            sys.stdout.write(text[-3000:])
        if watcher:
            procs = watcher.processes()
            links = [p for p in procs if p["name"] == "link.exe" and p["wall"]]
            record["link_step_processes"] = dict((n, sum(1 for p in procs if p["name"] == n))
                                                 for n in ("link.exe", "cl.exe", "ml.exe"))
            if links:
                first = min(p["start"] for p in links)
                last = max(p["end"] for p in links)
                record["link_exe_wall"] = round(sum(p["wall"] for p in links), 1)
                record["link_exe_peak_mb"] = max(p["peak_mb"] for p in links)
                record["before_link_exe"] = round(first - t2, 1)
                record["after_link_exe"] = round(t3 - last, 1)
            record["link_step_cpu"] = None if cpu is None else round(cpu, 1)
    else:
        record["result"] = "BUILD_OK (not linked)"
    record["total_wall"] = round(time.time() - t_begin, 1)
    record["objects"] = sorted(objects, key=lambda o: o["start"])

    out_path = Path(args.out) if args.out else TMP / "build_timing.json"
    with open(out_path, "w", encoding="utf-8") as fh:
        json.dump(record, fh, indent=1)
    show(record, args.top)
    print("written: %s" % out_path, file=sys.stderr)
    print(record["result"].split(" ")[0])
    return 0 if record["result"].startswith("BUILD_OK") else 1


# ---------------------------------------------------------------- reports

def mmss(seconds):
    if seconds is None:
        return "-"
    seconds = int(round(seconds))
    return "%d:%02d" % (seconds // 60, seconds % 60) if seconds < 3600 else "%d:%02d:%02d" % (
        seconds // 3600, seconds // 60 % 60, seconds % 60)


SUMMARY = [
    ("objects compiled", lambda r: "%s of %s%s" % (r.get("objects_compiled"), r.get("objects_total"),
                                                     "" if r.get("clean") else " (not clean)")),
    ("units / their members / single files", lambda r: "%s / %s / %s" % (r.get("units"), r.get("unit_members"),
                                                                       r.get("singles"))),
    ("-j", lambda r: str(r.get("jobs"))),
    ("configure", lambda r: mmss(r.get("configure"))),
    ("precompiled header", lambda r: mmss(r.get("pch"))),
    ("compile wall", lambda r: mmss(r.get("compile_wall"))),
    ("compile wall sum", lambda r: mmss(r.get("compile_wall_sum"))),
    ("compile CPU sum", lambda r: mmss(r.get("compile_cpu_sum"))),
    ("parallel use (wall sum / (wall x j))", lambda r: "%s" % r.get("parallel_use")),
    ("longest object", lambda r: "%s %s (%s members)" % (mmss(r["longest"]["wall"]), r["longest"]["source"],
                                                         r["longest"]["members"]) if r.get("longest") else "-"),
    ("tail (last object alone)", lambda r: mmss(r.get("tail"))),
    ("largest compile peak memory", lambda r: "%s MB" % r.get("compile_peak_mb") if r.get("compile_peak_mb") else "-"),
    ("link step wall", lambda r: mmss(r.get("link_step_wall"))),
    ("  before link.exe", lambda r: mmss(r.get("before_link_exe"))),
    ("  link.exe", lambda r: mmss(r.get("link_exe_wall"))),
    ("  after link.exe", lambda r: mmss(r.get("after_link_exe"))),
    ("link.exe peak memory", lambda r: "%s MB" % r.get("link_exe_peak_mb") if r.get("link_exe_peak_mb") else "-"),
    ("total", lambda r: mmss(r.get("total_wall"))),
    ("result", lambda r: r.get("result", "-")),
]


def show(record, top):
    print("build timing %s  (%s, head %s)" % (record.get("tag") or "", record.get("date"), (record.get("head") or "")[:9]))
    for label, fn in SUMMARY:
        print("  %-38s %s" % (label, fn(record)))
    objs = sorted(record.get("objects", []), key=lambda o: -o["wall"])[:top]
    if objs:
        print("  longest objects:")
        print("    %8s %8s %8s %7s %7s  %s" % ("wall", "cpu", "peak MB", "members", "lines", "source"))
        for o in objs:
            print("    %8s %8s %8s %7d %7d  %s" % (mmss(o["wall"]), mmss(o["cpu"]), o["peak_mb"] if o["peak_mb"]
                                                   is not None else "-", o["members"], o["lines"], o["source"]))


def compare(a, b, top):
    la, lb = a.get("tag") or "A", b.get("tag") or "B"
    print("%-38s %24s %24s" % ("", la, lb))
    for label, fn in SUMMARY:
        print("%-38s %24s %24s" % (label, fn(a)[:24], fn(b)[:24]))
    wa = dict((o["source"], o["wall"]) for o in a.get("objects", []))
    wb = dict((o["source"], o["wall"]) for o in b.get("objects", []))
    only_a = sorted(set(wa) - set(wb), key=lambda s: -wa[s])
    only_b = sorted(set(wb) - set(wa), key=lambda s: -wb[s])
    both = sorted(set(wa) & set(wb), key=lambda s: -abs(wb[s] - wa[s]))
    print("\n%d objects only in %s (%s wall sum), %d only in %s (%s wall sum), %d in both"
          % (len(only_a), la, mmss(sum(wa[s] for s in only_a)), len(only_b), lb, mmss(sum(wb[s] for s in only_b)),
             len(both)))
    for title, rows in (("longest only in " + la, [(s, wa[s], None) for s in only_a[:top]]),
                        ("longest only in " + lb, [(s, None, wb[s]) for s in only_b[:top]]),
                        ("largest change in both", [(s, wa[s], wb[s]) for s in both[:top]])):
        if rows:
            print("  %s:" % title)
            for s, x, y in rows:
                print("    %8s %8s  %s" % (mmss(x), mmss(y), s))


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = parser.add_subparsers(dest="mode", required=True)
    r = sub.add_parser("run", help="build and time it")
    r.add_argument("-j", "--jobs", type=int, default=0, help="concurrent compiles (default: one per core)")
    r.add_argument("--clean", action="store_true", help="delete the target's objects first, so everything compiles")
    r.add_argument("--no-configure", action="store_true", help="use the existing build.make")
    r.add_argument("--no-link", action="store_true", help="compile only")
    r.add_argument("--tag", default="", help="a name for this build in the JSON and the reports")
    r.add_argument("--out", help="JSON to write (default build-RelWithDebInfo/batch/build_timing.json)")
    r.add_argument("--top", type=int, default=10, help="objects to list")
    r.add_argument("filter", nargs="*", help="only objects whose path contains one of these (a quick test)")
    s = sub.add_parser("show", help="print a JSON's summary")
    s.add_argument("json")
    s.add_argument("--top", type=int, default=10)
    c = sub.add_parser("compare", help="compare two JSONs")
    c.add_argument("a")
    c.add_argument("b")
    c.add_argument("--top", type=int, default=10)
    args = parser.parse_args()
    if args.mode == "run":
        raise SystemExit(run(args))
    load = lambda p: json.load(open(p, encoding="utf-8"))
    if args.mode == "show":
        show(load(args.json), args.top)
    else:
        compare(load(args.a), load(args.b), args.top)


if __name__ == "__main__":
    main()
