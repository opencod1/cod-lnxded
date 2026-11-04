"""lreg.py FILE NAME [--full]: what GCC's register allocators saw for one function.

Prints each pseudo's refs, lifetime and calls crossed, the allocation order, and each pseudo's
conflicts (hard regs at the end of the list: 0 eax, 1 edx, 2 ecx, 3 ebx, 4 esi, 5 edi, 8.. x87).
--full prints the whole .lreg dump. See docs/porting-notes.md for how to read it.
"""
import os, re, shutil, subprocess, sys, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M


def section(path, name):
    t = open(path, errors="replace").read()
    m = re.search(r"^;; Function %s\n.*?(?=^;; Function |\Z)" % re.escape(name), t, re.M | re.S)
    return m.group(0) if m else ""


def main():
    src, name = sys.argv[1], sys.argv[2]
    tmp = tempfile.mkdtemp(prefix="lreg")
    cmd = [M.GCC] + M.DEFAULT_FLAGS.split() + M.system_includes() + ["-dl", "-dg", "-S",
           os.path.join(REPO, src), "-o", os.path.join(tmp, "x.s")]
    r = subprocess.run(cmd, stderr=subprocess.PIPE, text=True, cwd=tmp)
    if r.returncode:
        print(r.stderr[-800:])
    lreg = greg = ""
    for f in os.listdir(tmp):
        if f.endswith("lreg"):
            lreg = section(os.path.join(tmp, f), name)
        elif f.endswith("greg"):
            greg = section(os.path.join(tmp, f), name)
    shutil.rmtree(tmp, ignore_errors=True)
    if "--full" in sys.argv:
        print(lreg)
        return
    for l in lreg[:lreg.find("(note ")].splitlines():
        if re.match(r"Register \d+ ", l):
            print(l)
    for l in greg.splitlines():
        if l.startswith(";;") and ("regs to allocate" in l or " conflicts:" in l):
            print(l)


if __name__ == "__main__":
    main()
