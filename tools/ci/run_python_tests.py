"""Run every python test script in the repository, each in its own interpreter.

usage: python tools/ci/run_python_tests.py

The tests are plain scripts rather than one pytest suite - each exits non-zero on a
failure and imports its subject from its own directory - so they are found by name
(test_*.py under tools/) and run one at a time with the test's directory as the working
directory. None of them needs the game executable, the compiler or a network.

Exits non-zero when any test script does.
"""

import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SKIP_DIRS = {"__pycache__", ".venv", "venv", "node_modules"}


def find_tests():
    tests = []
    for path in sorted((ROOT / "tools").rglob("test_*.py")):
        if SKIP_DIRS.intersection(path.relative_to(ROOT).parts):
            continue
        tests.append(path)
    return tests


def main():
    tests = find_tests()
    if not tests:
        print("no test_*.py found under tools/")
        return 1
    failed = []
    for path in tests:
        name = path.relative_to(ROOT).as_posix()
        start = time.time()
        result = subprocess.run([sys.executable, str(path)], cwd=str(path.parent),
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        output = result.stdout.decode("utf-8", "replace")
        verdict = "PASS" if result.returncode == 0 else "FAIL"
        print("%s %s (%.1fs)" % (verdict, name, time.time() - start))
        if result.returncode != 0:
            failed.append(name)
            print(output)
    print("\n%d of %d test scripts passed" % (len(tests) - len(failed), len(tests)))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
