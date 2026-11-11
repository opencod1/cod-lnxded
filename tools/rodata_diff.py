"""
rodata_diff.py -- compare the string literals of a built ELF with retail's.

A fidelity metric while the build cannot be byte-compared: every message,
cvar name and format string lives in .rodata, so
    only-in-ours    means code retail doesn't have (Windows-only paths, tree-only
                    helpers), and
    only-in-retail  means code we're missing or that says something different.

C/C++ runtime strings (our toolchain's libc++/libunwind, retail's GCC 2.95
libgcc/RTTI) are filtered out, and strings are matched as substrings both ways:
modern linkers merge string tails ("kick" lives inside "...kick"), and GCC 2.95
sometimes leaves a stray byte in front of a literal.

usage:
    python tools/rodata_diff.py [ours] [retail] [--all]
defaults: build/cod_lnxded vs ../CoD1symbols/1.1/Linux/cod_lnxded (or $COD1_RETAIL_DIR)
"""
import os
import re
import struct
import sys

DEFAULT_OURS = "build/cod_lnxded"
DEFAULT_RETAIL = os.path.join(os.environ.get("COD1_RETAIL_DIR") or os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "CoD1symbols", "1.1", "Linux"), "cod_lnxded")

TOOLCHAIN = re.compile("|".join([
    r"itanium_demangle", r"libunwind", r"libc\+\+", r"DW_", r"CIE ", r"FDE ", r"leb128",
    r"_Unwind", r"__cxa", r"cxxabi", r"^operator", r"^St\d", r"^N\d", r"type_info",
    r"bad_typeid", r"bad_exception", r"bad_cast", r"bad_alloc", r"^9exception",
    r"Internal Compiler Bug", r"_Sat ", r"decimal\d", r"char\d+_t", r"thunk to",
    r"for module", r"^typeinfo", r"^vtable", r"^VTT", r"terminat", r"unexpected",
    r"[Rr]egister", r"phase\d", r"_cast$", r"^sizeof", r"^alignof", r"^noexcept",
    r"^decltype", r"nullptr", r"objc", r"_block_invoke", r"guard variable",
    r"unsigned (char|short|int|long)", r"long double", r"wchar_t", r"__float128",
    r"__int128", r"std::", r"basic_", r"allocator", r"string literal",
    r"reference temporary", r"thread-local", r"template parameter", r"_dl_find_object",
    r"getEncodedP", r"getTableEntrySize", r"evaluateExpression", r"search table",
    r"binary search", r"x86 float", r"_GLOBAL__N", r"anonymous namespace", r"block-literal",
    r"enable_if", r"^yptnk$", r"^%LaL$", r"^MbP\?",
    # libc++abi demangler / runtime vocabulary
    r"^ (complex|const|imaginary|noexcept|requires |volatile)$", r"^ at offset $",
    r"decltype", r"operator", r"lambda", r"friend ", r"typename ", r"virtual function",
    r"^PKD[a-z]$", r"\[abi:", r"_BitInt", r"_Float", r"__uuidof", r"construction vtable",
    r"^(enum|false|true|half|throw ?|typeid |uncaught|unsigned |template<)$",
    r"pixel vector", r"invocation function", r"pointer encoding", r"DWARF", r"LEB128",
    r"bad_array_new_length",
    r"^ !\"#\$%&", r"^0123456789ABCDEF$",
]))


def rodata_strings(path, minlen=4):
    d = open(path, "rb").read()
    shoff = struct.unpack_from("<I", d, 32)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 46)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
    names = secs[shstrndx]

    def nm(off):
        return d[names[4] + off:d.index(b"\0", names[4] + off)].decode()

    out = set()
    for s in secs:
        if nm(s[0]) in (".rodata", ".data"):
            blob = d[s[4]:s[4] + s[5]]
            for m in re.finditer(rb"[\x09\x0a\x20-\x7e]{%d,}" % minlen, blob):
                out.add(m.group().decode())
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    ours = args[0] if args else DEFAULT_OURS
    retail = args[1] if len(args) > 1 else DEFAULT_RETAIL
    show_all = "--all" in sys.argv

    O, R = rodata_strings(ours), rodata_strings(retail)

    def keep(s):
        return re.search(r"[A-Za-z]{3}", s) and not TOOLCHAIN.search(s)

    sep = "\n\x01\n"
    blob_o, blob_r = sep.join(O), sep.join(R)
    only_o = sorted(s for s in O - R if keep(s) and s not in blob_r)
    only_r = sorted(s for s in R - O if keep(s) and s not in blob_o and s[1:] not in blob_o)
    total = len([s for s in R if keep(s)])
    common = total - len(only_r)

    limit = None if show_all else 60
    print(f"== only in ours ({len(only_o)})")
    for s in only_o[:limit]:
        print("  " + repr(s)[:110])
    print(f"== only in retail ({len(only_r)})")
    for s in only_r[:limit]:
        print("  " + repr(s)[:110])
    print(f"\nretail strings present in ours: {common}/{total} ({100.0 * common / max(total, 1):.1f}%)")


if __name__ == "__main__":
    main()
