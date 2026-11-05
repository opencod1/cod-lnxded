"""Write the headers that declare small functions in retail's order.

GCC defers small functions to the end of the file and writes them in order of first declaration, so
retail's order of them comes from where it first declared them. This finds which functions our
compile defers, sorts them by retail address, and writes each family's block of prototypes, which
its header includes ahead of its own prototypes. A global address sort suits every file at once,
because a file's functions are in address order in retail whatever other files' are doing.

A static can't sit in a shared header unconditionally, so one that retail wrote ahead of a global is
wrapped in the macro its file defines before its includes (DECL_ORDER_<FILE>). Likewise the universal
and bg blocks are for the files that define DECL_ORDER_Q or DECL_ORDER_BG. Statics after the last
global stay where the file declares them, as long as that's in order.

The blocks are checked in and need no retail binary. Run this again when a function's size or set
changes, then `order.py` shows what is still out of place.

usage:
    python tools/gcc295/decl_order.py [-n] [-v]     (-n: don't write; -v: list what's out of place)
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import order as O

# block file, and the sources it covers
FAMILIES = [
    ("src/universal/q_decl_order.h", lambda b: b in ("com_math.c", "q_shared.c", "q_parse.c")),
    ("src/game_mp/bg_decl_order.h", lambda b: b.startswith("bg_")),
    ("src/game_mp/g_decl_order.h", lambda b: b.startswith("g_")),
]
# types defined after a block's place in its header: only ever used through pointers, so the tag will do
TAGS = {
    "XAnimTree": "struct XAnimTree_s", "XAnim": "struct XAnim_s", "XModel": "struct XModel_s",
    "DObjAnimMat": "struct DObjAnimMat_s", "matrix43_t": "struct matrix43_s", "g_hudelem_t": "struct g_hudelem_s",
    "weaponFireInfo_t": "struct weaponFireInfo_s", "scr_classStruct_t": "struct scr_classStruct_s",
    "cplane_t": "struct cplane_t", "gentity_t": "struct gentity_s", "entityState_t": "struct entityState_s",
}
# and a function pointer typedef local to the file
SPELLED = {"Scr_GetMethod": "void ( *Scr_GetMethod( const char **pName, int *pDeveloper ) )( unsigned int entnum );"}
# variables retail declared among its functions, which decides their place in .dynsym: name -> what they go before
VARIABLES = {
    "PM_SetProneMovementOverride": ["bg_viewheight_crouched", "bg_viewheight_prone"],
    "G_UpdateCvars": ["g_filterBan"],
}
# without the blocks: they mustn't affect their own replacement
OFF = M.DEFAULT_FLAGS + " -DDECL_ORDER_OFF"
MARK = "\nextern void decl_order_call_(void);\nvoid decl_order_end_(void) {\n" + "decl_order_call_();\n" * 200 + "}\n"


def split_written(src):
    """(written at definition, deferred) as object_layout rows, in the order written: a big function
    added to the end of the file separates them."""
    tmp = os.path.join(M.OUT, os.path.basename(src))
    with open(tmp, "w", encoding="latin1") as f:
        f.write('#include "%s"\n' % src.replace("\\", "/"))
        f.write(MARK)
    flags = OFF + " -I" + os.path.dirname(src).replace("\\", "/")
    obj = M.compile_one(tmp, flags, False, None, ".mark")
    os.remove(tmp)
    if not obj:
        return None
    rows = O.object_layout(obj)
    i = [r[1] for r in rows].index("decl_order_end_")
    return rows[:i], rows[i + 1:]


def chunks(path):
    """Each file-scope declaration of a preprocessed file, as (text, is a definition)."""
    text = re.sub(r"^#.*$", "", open(path, encoding="latin1").read(), flags=re.M)
    out = []
    depth = 0
    start = 0
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            q = c
            i += 1
            while text[i] != q:
                i += 2 if text[i] == "\\" else 1
        elif c == "{":
            if depth == 0:
                out.append((text[start:i], True))
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                start = i + 1
        elif c == ";" and depth == 0:
            out.append((text[start:i], False))
            start = i + 1
        i += 1
    return out


def declarations(src):
    """({name: prototype from its definition}, {name: index of its first file-scope mention})"""
    out = os.path.join(M.OUT, "decl_order.i")
    subprocess.run([M.GCC] + OFF.split() + M.system_includes() + ["-E", src, "-o", out],
                   stderr=subprocess.PIPE)
    protos, first = {}, {}
    for k, (text, is_def) in enumerate(chunks(out)):
        text = " ".join(text.split())
        m = re.search(r"\b([A-Za-z_]\w*)\s*\(", re.sub(r"__attribute__\s*\(\(.*?\)\)", "", text))
        if not m:
            continue
        first.setdefault(m.group(1), k)
        if is_def and text.endswith(")") and "=" not in text:
            protos[m.group(1)] = text + ";"
    return protos, first


def main():
    R = M.retail_funcs()
    per = {f[0]: [] for f in FAMILIES}
    macros = []
    still = []
    for src in M.game_sources():
        base = os.path.basename(src)
        block = next((f[0] for f in FAMILIES if f[1](base)), None)
        if not block:
            continue
        s = split_written(src)
        if not s:
            continue
        protos, first = declarations(src)
        rows = sorted((r for r in s[1] if r[1] in R), key=lambda r: R[r[1]][0])
        # statics that can stay in the file: those after the last global, in the order declared
        keep = len(rows)
        while keep > 0 and not rows[keep - 1][3]:
            if keep < len(rows) and first.get(rows[keep - 1][1], 0) > first.get(rows[keep][1], 0):
                break
            keep -= 1
        macro = None
        for i, r in enumerate(rows[:keep]):
            name = r[1]
            if name not in protos:
                print("  no definition found:", name)
                continue
            if not r[3]:
                macro = "DECL_ORDER_" + re.sub(r"\W", "_", os.path.splitext(base)[0]).upper()
            per[block].append((R[name][0], name, protos[name], None if r[3] else macro))
        if macro:
            macros.append((base, macro))
        # what is written at definition has to be moved by hand
        at = [R[r[1]][0] for r in s[0] if r[1] in R]
        for i in O.moved_functions(at) if at else []:
            still.append((base, [r[1] for r in s[0] if r[1] in R][i], "written at definition, out of order"))
        hi = max(at) if at else 0
        for r in rows:
            if R[r[1]][0] < hi:
                still.append((base, r[1], "deferred here, written at definition in retail"))
    for path, rows in per.items():
        rows.sort()
        print("%s: %d prototypes" % (path, len(rows)))
        if "-n" in sys.argv:
            continue
        guard = re.sub(r"\W", "_", os.path.basename(path)).upper()
        text = []
        tags = set()
        for a_, name, proto, macro in rows:
            proto = SPELLED.get(name, proto)
            for k, v in TAGS.items():
                if re.search(r"\b%s\b" % k, proto):
                    proto = re.sub(r"\b%s\b" % k, v, proto)
                    tags.add(v)
            text += ["extern vmCvar_t %s;\n" % v for v in VARIABLES.get(name, [])]
            text.append("#ifdef %s\n%s\n#endif\n" % (macro, proto) if macro else proto + "\n")
        with open(os.path.join(M.REPO, path), "w", newline="\n", encoding="latin1") as f:
            f.write("/* Tree-only, written by tools/gcc295/decl_order.py. GCC writes small functions out in order of\n"
                    "   first declaration, so declaring them here, in retail's address order, gives retail's layout. */\n"
                    "#ifndef %s\n#define %s\n\n" % (guard, guard))
            for t in sorted(tags):
                f.write(t + ";\n")
            f.write("\n" if tags else "")
            f.write("".join(text))
            f.write("\n#endif\n")
    for base, macro in macros:
        print("  %s defines %s" % (base, macro))
    print("%d functions can't be placed by declaration order" % len(still))
    if "-v" in sys.argv:
        for row in still:
            print("  %-26s %-40s %s" % row)


if __name__ == "__main__":
    main()
