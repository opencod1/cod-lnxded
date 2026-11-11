"""Declare each engine file's deferred functions in retail cod_lnxded's order, with one generated block per file.

GCC 2.95 writes the functions it deferred in the order they were first declared (see layout_lnxded.py).
Retail's headers were Q3's, with full prototype lists; vanilla's are sparse (MSVC compiled many calls through
implicit declarations), so many functions here are first declared by their definitions. For each C file of
the engine whose deferred functions are out of retail's order, this writes a block of their prototypes, in
retail's address order, just before the earliest place one of them is declared now. The block is marked
/* decl order: FILE */ ... /* end decl order: FILE */ and is the only change to the file it goes in; existing
prototypes stay as they are.

A block in a header is for its own file only: it is under DECL_ORDER_<FILE>, which that file defines before
its includes, so it can declare statics and no other file sees prototypes it declares its own way. Prototypes are the definitions' preprocessed
text. Blocks from an earlier run are removed first, so the analysis sees the tree without them.

C++ files are left out (g++ orders deferred functions by its own rules), and so is stock zlib.

usage:
    python tools/gcc295/decl_order_lnxded.py [files] [-n] [--remove]
        -n        report what would be written
        --remove  only take the blocks out
"""
import bisect
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import match as M
import layout_lnxded as L

BEGIN = "/* decl order: %s */"
END = "/* end decl order: %s */"
BEGIN_HEADER = "#ifdef %s\t/* decl order: %s */"
END_HEADER = "#endif\t/* decl order: %s */"
BLOCK_RE = re.compile(r"^(?:#ifdef \w+\t)?/\* decl order: (\S+) \*/\r?\n.*?"
                      r"^(?:#endif\t/\* decl order|/\* end decl order): \1 \*/\r?\n", re.S | re.M)
# types a block needs before they are defined: spelled as their struct tags, declared at the top of the block
TAGS = {"cmStaticModelLink_t": "struct cmStaticModelLink_t"}
DEFINE_RE = re.compile(r"^#define DECL_ORDER_\w+\t/\* decl order \*/\r?\n", re.M)


def code_only(line):
    """LINE with string and character literals blanked, so their braces don't count."""
    return re.sub(r'"(?:[^"\\]|\\.)*"' + r"|'(?:[^'\\]|\\.)*'", '""', line)

def read(path):
    raw = open(path, "rb").read().decode("latin1")
    return raw, ("\r\n" if "\r\n" in raw else "\n")


def remove_blocks(only=None):
    """Take out the blocks (and DECL_ORDER defines) of the files named in ONLY, a set of basenames, or of all."""
    changed = []
    for root, dirs, files in os.walk(ML.SRC):
        for f in files:
            if not f.endswith((".h", ".c", ".inc")):
                continue
            path = os.path.join(root, f)
            raw, nl = read(path)
            if "decl order" not in raw:
                continue
            new = BLOCK_RE.sub(lambda m: "" if only is None or m.group(1) in only else m.group(0), raw)
            if only is None or f in only:
                new = DEFINE_RE.sub("", new)
            if new != raw:
                open(path, "wb").write(new.encode("latin1"))
                changed.append(path)
    return changed


def preprocessed(src):
    out = os.path.join(ML.OUT, "decl_order_lnxded.i")
    subprocess.run([M.GCC] + ML.FLAGS.split() + ["-I" + os.path.join(ML.SRC, "qcommon"), "-E", src, "-o", out],
                   stderr=subprocess.PIPE)
    return out


def scan(src):
    """({name: prototype text from its definition}, {name: (index, file, line) of its first file-scope mention},
    struct_typedefs())."""
    protos, sites = {}, {}
    depth = 0
    cur, line = src, 1
    pending = []          # text of the current file-scope statement, for definitions
    body = []
    index = 0
    for raw in open(preprocessed(src), encoding="latin1"):
        m = re.match(r'^# (\d+) "([^"]*)"', raw)
        if m:
            line, cur = int(m.group(1)), m.group(2).replace("\\\\", "\\")
            continue
        index += 1
        if depth == 0:
            for name in re.findall(r"\b([A-Za-z_]\w*)\s*\(", raw):
                sites.setdefault(name, (index, cur, line))
            stmt = raw.split("{")[0]
            pending.append(stmt)
            if "{" in raw:
                text = " ".join("".join(pending).split())
                mm = re.search(r"\b([A-Za-z_]\w*)\s*\(", re.sub(r"__attribute__\s*\(\(.*?\)\)", "", text))
                if mm and text.endswith(")") and "=" not in text:
                    protos.setdefault(mm.group(1), text + ";")
                pending = []
            elif raw.rstrip().endswith(";") or raw.strip().startswith("}"):
                pending = []
        code = code_only(raw)
        body.append(code)
        depth += code.count("{") - code.count("}")
        if depth != 0:
            pending = []
        line += 1
    return protos, sites, struct_typedefs(body)


def struct_typedefs(body):
    """{typedef name: (struct or union tag, index of the line that completes it)} for SRC's struct typedefs.
    BODY is the preprocessed text, one entry per line, numbered from 1 as scan() numbers them."""
    text = "\n".join(body)
    starts = [0]
    for l in body:
        starts.append(starts[-1] + len(l) + 1)
    out = {}
    for m in re.finditer(r"\btypedef\s+(struct|union)\s+(\w+)\s*(\{|\**\s*(\w+)\s*;)", text):
        kind, tag = m.group(1), m.group(2)
        if m.group(3) != "{":
            out.setdefault(m.group(4), ("%s %s" % (kind, tag), bisect.bisect(starts, m.end())))
            continue
        depth, i = 0, m.end() - 1
        while i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        mm = re.match(r"\s*(\w+)\s*;", text[i + 1:i + 200])
        if mm:
            out.setdefault(mm.group(1), ("%s %s" % (kind, tag), bisect.bisect(starts, i)))
    return out


def statement_start(lines, i):
    """Back up from line I to where its statement starts."""
    k = i
    while k > 0 and k > i - 4:
        prev = lines[k - 1].strip()
        if not prev or prev.endswith((";", "}", "{", "*/")) or prev.startswith(("#", "//", "/*", "*")):
            break
        k -= 1
    return k


def main():
    dry = "-n" in sys.argv
    named = [os.path.abspath(f) for f in sys.argv[1:] if not f.startswith("-")]
    files = [f for f in (named or ML.sources()) if f.endswith(".c") and "zlib" not in f]
    removed = remove_blocks({os.path.basename(f) for f in files} if named else None) if not dry else []
    if "--remove" in sys.argv:
        print("removed blocks from %d files" % len(removed))
        return
    retail = ML.Retail()
    units = ML.analyse(files, ML.FLAGS, retail, None)
    inserts = {}      # path -> [(line index, block lines)]
    defines = {}      # .c path -> macro
    for u in units:
        pcs = {n: pc for n, b, m, pc, st in u.rows if pc is not None}
        src = os.path.join(ML.SRC, u.rel)
        s = L.split_written(src)
        if not s:
            print("%-28s failed to compile with the marker" % u.rel)
            continue
        deferred = [n for n in s[1] if n in pcs]
        want = sorted(deferred, key=lambda n: pcs[n])
        if want == deferred:
            continue
        protos, sites, typedefs = scan(src)
        missing = [n for n in want if n not in protos or n not in sites]
        if missing:
            print("%-28s no definition text for %s; skipped" % (u.rel, ", ".join(missing)))
            continue
        first = min(sites[n] for n in want)
        path = os.path.normpath(first[1] if os.path.isabs(first[1]) else os.path.join(ML.SRC, first[1]))
        in_header = os.path.normcase(path) != os.path.normcase(src)
        base = os.path.basename(src)
        macro = "DECL_ORDER_" + re.sub(r"\W", "_", os.path.splitext(base)[0]).upper()
        body = []
        statics = 0
        tags = []
        for n in want:
            p = protos[n]
            late = dict(TAGS)
            late.update({k: v for k, (v, at) in typedefs.items() if at >= first[0]})
            for k, v in late.items():
                if re.search(r"\b%s\b" % k, p) and not p.startswith(v):
                    p = re.sub(r"(?<!struct )\b%s\b" % k, v, p)
                    if v + ";" not in tags:
                        tags.append(v + ";")
            statics += 1 if re.match(r"(static|extern inline|__inline)\b", p) else 0
            body.append(p)
        if in_header:
            defines[src] = macro
        block = [(BEGIN_HEADER % (macro, base)) if in_header else (BEGIN % base)] + tags + body + [(END_HEADER if in_header else END) % base]
        raw, nl = read(path)
        lines = raw.split(nl)
        at = statement_start(lines, first[2] - 1)
        inserts.setdefault(path, []).append((at, block))
        print("%-28s %d prototypes before %s:%d%s" % (u.rel, len(want), os.path.relpath(path, ML.SRC), at + 1,
                                                    " (under %s, %d statics)" % (macro, statics) if in_header else ""))
    if dry:
        return
    for path, items in inserts.items():
        raw, nl = read(path)
        lines = raw.split(nl)
        for at, block in sorted(items, key=lambda x: -x[0]):
            lines[at:at] = block
        open(path, "wb").write(nl.join(lines).encode("latin1"))
    for src, macro in defines.items():
        raw, nl = read(src)
        lines = raw.split(nl)
        # before the first #include
        k = next(i for i, l in enumerate(lines) if l.startswith("#include"))
        lines[k:k] = ["#define %s\t/* decl order */" % macro]
        open(src, "wb").write(nl.join(lines).encode("latin1"))


if __name__ == "__main__":
    main()
