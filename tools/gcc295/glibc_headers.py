"""Install glibc 2.1.1's headers for i686-pc-linux-gnu, as `make install-headers` would.

Retail cod_lnxded needs GLIBC_2.1 and its crt files were built by Red Hat 6.x's egcs-1.1.2,
so retail was compiled against glibc 2.1.x headers. Their inline functions and macros
(<bits/string2.h>, <bits/mathinline.h>...) are part of the code GCC generates, so the
matching build uses them instead of a modern glibc's.

This reproduces glibc's own rules without running its configure/make:
- the sysdeps directory list configure computes for i686-pc-linux-gnu (configure.in's
  machine/base/ostry search, elf dirs, Implies expansion);
- every subdirectory's `headers` list (libio is the stdio implementation on Linux), each
  header taken from the first sysdeps directory that has it, else from its subdirectory;
- the two generated headers (bits/stdio_lim.h, gnu/stubs.h).
Then four dated glibc changes retail's headers predate are reverted (1999-04-29 to 1999-05-24: __bzero, the
small memset stores, tolower for C++, FD_ZERO's memory output).
Kernel headers (<linux/...>, <asm/...>) are not part of glibc: zig's are copied in.

Source: glibc-2.1.1.tar.gz (ftp.gnu.org/gnu/glibc/) extracted into toolchain/src/.
Output: toolchain/gcc295/i686-pc-linux-gnu/include (searched by default; no -I needed)
usage: python tools/gcc295/glibc_headers.py
"""
import os
import re
import shutil

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(REPO, "toolchain", "src", "glibc-2.1.1")
# the cross compiler's TOOL_INCLUDE_DIR, searched after gcc's own headers like /usr/include
OUT = os.path.join(REPO, "toolchain", "gcc295", "i686-pc-linux-gnu", "include")


def exists(rel):
    return os.path.isdir(os.path.join(SRC, rel))


# Red Hat 6.x built glibc for i386, so /usr/include came from the i386 sysdeps: its generic
# <bits/string.h> turns memset( p, 0, n ) into a __bzero call, as retail's code shows, where
# the i486 one (which an i686 build would install) expands string functions inline.
MACHINE = os.environ.get("GLIBC_MACHINE", "i386")


def sysdirs():
    """configure.in's sysnames for host MACHINE-pc-linux-gnu (no add-ons, with_fp=yes, elf)."""
    m = {"i386": [], "i486": ["/i386/i486"], "i586": ["/i386/i586"], "i686": ["/i386/i686"]}[MACHINE]
    mach = [x for d in m for x in (d + "/fpu", d)] + ["/i386/fpu", "/i386"]
    base = ["/unix/sysv", "/unix"]
    vendor = ["/pc", ""]
    ostry = ["/linux-gnu", "/linux", ""]
    names = []
    for b in base + [""]:
        for m0 in mach + [""]:
            for v in vendor:
                for o in ostry:
                    for m in mach + [""]:
                        if m0 + b + v + o + m:
                            t = "sysdeps" + m0 + b + v + o + m
                            if exists(t):
                                names.append(t)
    elf = ["sysdeps%s/elf" % m for m in mach if exists("sysdeps%s/elf" % m)]
    todo = elf + names
    out = []
    while todo:
        name = todo.pop(0)
        if name in out:
            continue
        implied = []
        imp = os.path.join(SRC, name, "Implies")
        if os.path.isfile(imp):
            for x in re.sub(r"#.*", "", open(imp).read()).split():
                if exists("sysdeps/" + x):
                    implied.append("sysdeps/" + x)
        out.append(name)
        parent = name.rsplit("/", 1)[0]
        todo = implied + todo + ([parent] if parent != "sysdeps" else [])
    return out + ["sysdeps/generic/elf", "sysdeps/generic"]


def make_lists(path, var):
    """All words assigned to VAR (=, :=, +=) in a Makefile, joined continuations;
    $(wildcard pattern) is expanded relative to the Makefile's directory."""
    import glob
    base = os.path.dirname(path)
    text = re.sub(r"\\\n", " ", open(path, encoding="latin1").read())
    words = []
    for m in re.finditer(r"^\s*%s\s*[:+]?=(.*)$" % var, text, re.M):
        value = m.group(1)
        for pat in re.findall(r"\$\(wildcard\s+([^)]*)\)", value):
            for p in pat.split():
                words += [os.path.relpath(f, base).replace("\\", "/")
                          for f in glob.glob(os.path.join(base, p))]
        value = re.sub(r"\$\([^)]*\)", " ", value)
        words += [w for w in value.split() if re.match(r"^[\w./+-]+$", w)]
    return words


def main():
    dirs = sysdirs()
    print("machine:", MACHINE)
    print("sysdeps:", " ".join(d[len("sysdeps/"):] for d in dirs))

    # subdirectory headers; Linux builds libio, not stdio
    subdirs = [d for d in sorted(os.listdir(SRC)) if os.path.isfile(os.path.join(SRC, d, "Makefile"))
               and d not in ("stdio", "include", "manual", "po", "hurd", "mach")]
    owner = {}
    for sd in subdirs:
        for h in make_lists(os.path.join(SRC, sd, "Makefile"), "headers"):
            owner.setdefault(h, sd)
    # headers the sysdeps Makefiles add (sysdep_headers)
    extra = []
    for d in dirs:
        mf = os.path.join(SRC, d, "Makefile")
        if os.path.isfile(mf):
            extra += make_lists(mf, "sysdep_headers")
    # top-level headers (features.h, errno.h, limits.h...): the top Makefile's
    # subdir-dirs = include
    for h in make_lists(os.path.join(SRC, "Makefile"), "headers"):
        owner.setdefault(h, "include")

    if os.path.isdir(OUT):
        shutil.rmtree(OUT)
    missing = []
    for h in sorted(set(owner) | set(extra)):
        src = next((os.path.join(SRC, d, h) for d in dirs if os.path.isfile(os.path.join(SRC, d, h))), None)
        if src is None and h in owner and os.path.isfile(os.path.join(SRC, owner[h], h)):
            src = os.path.join(SRC, owner[h], h)
        if src is None:
            missing.append(h)
            continue
        dst = os.path.join(OUT, h)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(src, dst)

    # Retail calls __bzero for memset( p, 0, n ) (game.mp.i386.so imports it): its headers
    # predate glibc's 1999-04-30 change that maps __bzero to __builtin_memset for GCC 2.9x
    # (Red Hat 6.0 shipped a glibc 2.1.1 snapshot from about then). Drop that mapping.
    s2 = os.path.join(OUT, "bits", "string2.h")
    t = open(s2, encoding="latin1").read()
    old = """/* GCC optimizes memset(s, 0, n) but not bzero(s, n).  */
#if defined __GNUC__ \\
    && (__GNUC__ > 2 || (__GNUC__ == 2 && __GNUC_MINOR__ > 90))
#  define __bzero(s, n) __builtin_memset (s, '\\0', n)
# endif
"""
    assert old in t, "string2.h: __bzero mapping not found"
    t = t.replace(old, "")
    # The 1999-04-29 change before it added inline stores for small constant sizes; the
    # older headers have only the plain memset -> __bzero macro.
    a = t.index("#ifndef _HAVE_STRING_ARCH_memset\n# if _STRING_ARCH_unaligned")
    b = t.index("# else\n#  define memset(s, c, n)", a)
    c = t.index("# endif\n", b)
    t = t[:a] + "#ifndef _HAVE_STRING_ARCH_memset\n" + t[b + len("# else\n"):c] + t[c + len("# endif\n"):]
    # Retail's C++ files still get the tolower macro, which glibc turned off for C++ on 1999-05-24.
    h = os.path.join(OUT, "ctype.h")
    c = open(h, encoding="latin1").read()
    old = "#if __GNUC__ >= 2 && defined __OPTIMIZE__ && !defined __cplusplus\n# define __tobody"
    assert old in c, "ctype.h: __tobody guard not found"
    open(h, "w", encoding="latin1", newline="\n").write(c.replace(old, "#if __GNUC__ >= 2 && defined __OPTIMIZE__\n# define __tobody"))
    open(s2, "w", encoding="latin1", newline="\n").write(t)
    # Retail's FD_ZERO has a memory output: glibc took it out on 1999-05-03 ("Remove memory output specification",
    # glibc commit 6dc0d457), three days after the __bzero change above. Put the 1999-01-07 form back.
    h = os.path.join(OUT, "bits", "select.h")
    c = open(h, encoding="latin1").read()
    old = ('			  : "=c" (__d0), "=D" (__d1)			      \\\n'
           '			  : "a" (0), "0" (sizeof (__fd_set)		      \\\n'
           '					  / sizeof (__fd_mask)),	      \\\n'
           '			    "1" (&__FDS_BITS (fdsp)[0])			      \\\n')
    assert old in c, "bits/select.h: __FD_ZERO not found"
    new = ('			  : "=m" (__FDS_BITS (fdsp)[__FDELT (__FD_SETSIZE)]), \\\n'
           '			    "=c" (__d0), "=D" (__d1)			      \\\n'
           '			  : "a" (0), "1" (sizeof (__fd_set)		      \\\n'
           '					  / sizeof (__fd_mask)),	      \\\n'
           '			    "2" (&__FDS_BITS (fdsp)[0])			      \\\n')
    open(h, "w", encoding="latin1", newline="\n").write(c.replace(old, new))

    # generated headers
    lim = open(os.path.join(SRC, "stdio-common", "stdio_lim.h.in")).read()
    # values glibc 2.1's build computes on Linux 2.2 (PATH_MAX 4095, OPEN_MAX 256)
    for k, v in (("L_tmpnam", "20"), ("TMP_MAX", "238328"), ("FILENAME_MAX", "4095"),
                 ("L_ctermid", "9"), ("L_cuserid", "9"), ("FOPEN_MAX", "256")):
        lim = lim.replace("@%s@" % k, v)
    os.makedirs(os.path.join(OUT, "bits"), exist_ok=True)
    open(os.path.join(OUT, "bits", "stdio_lim.h"), "w", newline="\n").write(lim)
    os.makedirs(os.path.join(OUT, "gnu"), exist_ok=True)
    open(os.path.join(OUT, "gnu", "stubs.h"), "w", newline="\n").write(
        "/* Generated by tools/gcc295/glibc_headers.py (glibc normally lists its\n"
        "   unimplemented functions here; none matter to this project). */\n")
    missing = [m for m in missing if m not in ("bits/stdio_lim.h", "gnu/stubs.h")]

    # not in the Makefile lists this script reads: malloc's and sunrpc's come from their own rules
    shutil.copy2(os.path.join(SRC, "malloc", "malloc.h"), os.path.join(OUT, "malloc.h"))
    os.makedirs(os.path.join(OUT, "rpc"), exist_ok=True)
    for h in os.listdir(os.path.join(SRC, "sunrpc", "rpc")):
        shutil.copy2(os.path.join(SRC, "sunrpc", "rpc", h), os.path.join(OUT, "rpc", h))
    # kernel headers, as /usr/include/linux and /usr/include/asm: Red Hat 6.2's kernel-headers-2.2.14-5.0 when
    # it has been extracted (tools/gcc295/rpm.py), else zig's modern ones
    rh = os.path.join(REPO, "toolchain", "src", "rh62-kernel-headers", "usr", "src", "linux-2.2.14", "include")
    if os.path.isdir(rh):
        for src, sub in (("linux", "linux"), ("asm-i386", "asm"), ("asm-generic", "asm-generic")):
            shutil.copytree(os.path.join(rh, src), os.path.join(OUT, sub), dirs_exist_ok=True)
        print("kernel headers: Red Hat 6.2's linux-2.2.14")
    else:
        import ziglang
        zinc = os.path.join(os.path.dirname(ziglang.__file__), "lib", "libc", "include")
        for d, sub in (("any-linux-any", "linux"), ("any-linux-any", "asm-generic"), ("any-linux-any", "asm"),
                       ("x86-linux-any", "asm")):
            shutil.copytree(os.path.join(zinc, d, sub), os.path.join(OUT, sub), dirs_exist_ok=True)
        print("kernel headers: zig's (modern)")
    n = sum(len(f) for _, _, f in os.walk(OUT))
    print("installed %d headers to %s" % (n, OUT))
    if missing:
        print("not found (%d): %s" % (len(missing), " ".join(missing)))


if __name__ == "__main__":
    main()
