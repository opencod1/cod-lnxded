"""Work out which retail address each of our static functions lives at, and record it.

Retail has no symbols for static functions, so match.py cannot compare them by name. This names
them in three ways, most reliable first: a script table in retail's data pairs each script name
with a function, a call from a function we can already align tells us where its callee is, and the
rest go to the retail static in the same file whose instructions are most alike. The result,
tools/gcc295/statics_map.txt, is what match.py reads to treat them like exported functions.

usage:
    python tools/gcc295/statics_map.py
"""
import bisect
import difflib
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import order as O
import statics as S
import capstone

MAP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "statics_map.txt")

# too unlike retail for the likeness step, so named by hand from position and instructions
BY_HAND = {
    ("bg_pmove.c", "PM_Friction"): 0x2e460,
    ("bg_pmove.c", "PM_CmdScale_Walk"): 0x2e690,
    ("bg_pmove.c", "PM_SetMovementDir"): 0x2e970,
    ("bg_pmove.c", "PM_ViewHeightAdjust"): 0x309d8,
    ("bg_weapon.c", "PM_Weapon_ReloadClipAmmo"): 0x37500,
    ("bg_weapon.c", "PM_Weapon_AllowReload"): 0x3803c,
    ("g_misc_mp.c", "G_PlayerTurretPositionAndBlend"): 0x515a8,
    # the same bytes with relocations masked: retail's field table says which is which
    ("g_hud_mp.c", "HudElem_SetFont"): 0x4c2f8,
    ("g_hud_mp.c", "HudElem_GetFont"): 0x4c320,
    ("g_hud_mp.c", "HudElem_SetAlignX"): 0x4c350,
    ("g_hud_mp.c", "HudElem_GetAlignX"): 0x4c378,
    ("g_hud_mp.c", "HudElem_SetAlignY"): 0x4c3a8,
    ("g_hud_mp.c", "HudElem_GetAlignY"): 0x4c3d0,
}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.syntax = capstone.CS_OPT_SYNTAX_ATT


def norm(code):
    out = []
    for i in md.disasm(bytes(code), 0):
        t = i.mnemonic + " " + i.op_str
        if t.startswith(("nop", "lea esi", "leal (%esi)", "movl %esi, %esi")):
            continue
        t = re.sub(r"^(j\w+|call\w*) .*", r"\1", t)
        t = re.sub(r"(?<![-\w$])0x[0-9a-f]{3,}(?=\(|,|$)|\$0x[0-9a-f]{3,}", "N", t)
        out.append(t)
    return out


def calls(code):
    """[(offset of the call, target offset)] for direct calls, in function-relative terms."""
    out = []
    for i in md.disasm(bytes(code), 0):
        if i.bytes[0] == 0xE8 and i.size == 5:
            out.append((i.address, i.address + 5 + int.from_bytes(i.bytes[1:5], "little", signed=True)))
    return out


def retail_tables(R):
    """{script name: set of function addresses} from { "name", function } pairs in retail's data."""
    d = open(M.RETAIL, "rb").read()
    ph, pn = struct.unpack_from("<I", d, 28)[0], struct.unpack_from("<H", d, 44)[0]
    loads = [s for s in (struct.unpack_from("<IIIIII", d, ph + i * 32) for i in range(pn)) if s[0] == 1]
    lo = min(v[0] for v in R.values())
    hi = max(v[0] + len(v[1]) for v in R.values())

    def name_at(va):
        for t, off, v, p, fs, ms in loads:
            if v <= va < v + fs:
                o = off + va - v
                b = d[o:d.index(b"\0", o)]
                return b.decode() if 0 < len(b) < 64 and all(32 < c < 127 for c in b) else None
        return None

    out = {}
    for t, off, v, p, fs, ms in loads:
        for k in range(max(0, hi - v) & ~3, fs - 8, 4):
            a, f = struct.unpack_from("<II", d, off + k)
            if lo <= f < hi and a >= hi:
                name = name_at(a)
                if name:
                    out.setdefault(name.lower(), set()).add(f)
    return out


def source_tables(src):
    """[(script name, function)] for { "name", function } entries in a source file."""
    text = open(src, encoding="latin1").read()
    return [(m.group(1).lower(), m.group(2)) for m in
            re.finditer(r'\{\s*"([^"]+)"\s*,\s*([A-Za-z_]\w*)\s*[,}]', text)]


def main():
    R = M.retail_funcs(True)
    unnamed = S.retail_unnamed(R)
    unnamed_at = {a: b for a, b in unnamed}
    claimed = {}
    objs = []
    for src in M.game_sources():
        obj = M.compile_one(src, M.DEFAULT_FLAGS, False, None, ".whole")
        if obj:
            objs.append((src, obj))
    # by script table: within the file's retail range, as names repeat across tables
    tables = retail_tables(R)
    for src, obj in objs:
        layout = [n for o, n, s, g in O.object_layout(obj) if g and n in R]
        if not layout:
            continue
        lo = min(R[n][0] for n in layout) - 0x3000
        hi = max(R[n][0] + len(R[n][1]) for n in layout) + 0x3000
        local = S.static_funcs(obj)
        for name, fn in source_tables(src):
            if fn not in local:
                continue
            at = [a for a in tables.get(name, ()) if lo <= a <= hi and a in unnamed_at]
            if len(at) == 1:
                claimed[(os.path.basename(src), fn)] = at[0]
    print("named by script tables: %d" % len(claimed))
    # by call: the function must be aligned instruction for instruction with retail
    for src, obj in objs:
        e = M.Elf(obj)
        text = e.sec(".text")
        funcs = sorted((v, n, s, (i >> 4)) for n, v, s, i, sh in e.symbols(".symtab") if (i & 15) == 2 and s and sh)
        locals_at = {v: n for v, n, s, bind in funcs if bind == 0}
        for v, n, s, bind in funcs:
            if bind == 0 or n not in R:
                continue
            ours = calls(e.d[text[4] + v:text[4] + v + s])
            theirs = calls(R[n][1])
            if [o for o, t in ours] != [o for o, t in theirs] and len(ours) != len(theirs):
                continue
            for (oo, ot), (ro, rt) in zip(ours, theirs):
                callee = locals_at.get(v + ot)
                target = R[n][0] + rt
                if callee and target in unnamed_at and target not in claimed.values():
                    claimed.setdefault((os.path.basename(src), callee), target)
    print("named with calls: %d" % len(claimed))
    # by likeness, within each file's retail range
    used = set(claimed.values())
    for src, obj in objs:
        base = os.path.basename(src)
        funcs = S.static_funcs(obj)
        layout = [n for o, n, s, g in O.object_layout(obj) if g and n in R]
        if not layout or not funcs:
            continue
        lo = min(R[n][0] for n in layout) - 0x3000
        hi = max(R[n][0] + len(R[n][1]) for n in layout) + 0x3000
        near = [(a, b, norm(b)) for a, b in unnamed if lo <= a <= hi]
        pairs = []
        for name, (val, b, mask) in funcs.items():
            if (base, name) in claimed:
                continue
            nb = norm(b)
            for a, r, nr in near:
                if a in used or abs(len(nb) - len(nr)) > max(6, len(nb) // 4):
                    continue
                ratio = difflib.SequenceMatcher(None, nb, nr, autojunk=False).quick_ratio()
                if ratio < 0.6:
                    continue
                ratio = difflib.SequenceMatcher(None, nb, nr, autojunk=False).ratio()
                pairs.append((ratio, name, a))
        for ratio, name, a in sorted(pairs, reverse=True):
            if a not in used and (base, name) not in claimed and ratio >= 0.6:
                claimed[(base, name)] = a
                used.add(a)
    claimed.update(BY_HAND)
    with open(MAP, "w", newline="\n") as f:
        for (base, name), a in sorted(claimed.items(), key=lambda kv: kv[1]):
            size = len(unnamed_at[a])
            f.write("%s %s %#x %d\n" % (base, name, a, size))
    print("named %d of %d retail statics" % (len(claimed), len(unnamed)))


if __name__ == "__main__":
    main()
