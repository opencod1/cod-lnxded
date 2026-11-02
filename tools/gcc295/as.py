"""Assemble GCC 2.95.2 output with zig (clang's assembler) as GNU as 2.9.x would.

clang encodes GCC's AT&T output the same way gas does, except for alignment padding: gas
fills code alignment with the lea/mov no-ops of tc-i386.c's i386_align_code, clang with
modern nopw/nopl forms. Alignment directives are rewritten to fill with 0x90, then every
run of 0x90 no-ops in an executable section is replaced by gas's pattern of the same
length (GCC itself never emits nop).

usage: python tools/gcc295/as.py input.s -o output.o
"""
import os
import re
import struct
import subprocess
import sys

# binutils tc-i386.c i386_align_code, 32-bit patterns for 1..15 bytes
_L6 = bytes.fromhex("8db600000000")        # leal 0L(%esi),%esi
_L7 = bytes.fromhex("8db42600000000")      # leal 0L(%esi,1),%esi
_E7 = bytes.fromhex("8dbc2700000000")      # leal 0L(%edi,1),%edi
GAS_NOPS = {
    1: bytes.fromhex("90"),
    2: bytes.fromhex("89f6"),              # movl %esi,%esi
    3: bytes.fromhex("8d7600"),            # leal 0(%esi),%esi
    4: bytes.fromhex("8d742600"),          # leal 0(%esi,1),%esi
    5: bytes.fromhex("908d742600"),
    6: _L6,
    7: _L7,
    8: bytes.fromhex("90") + _L7,
    9: bytes.fromhex("89f6") + _E7,
    10: bytes.fromhex("8d7600") + _E7,
    11: bytes.fromhex("8d742600") + _E7,
    12: _L6 + bytes.fromhex("8dbf00000000"),
    13: _L6 + _E7,
    14: _L7 + _E7,
    15: bytes.fromhex("eb0d") + b"\x90" * 13,
}

_ALIGN = re.compile(r"^(\s*\.(?:p2align|balign|align)\s+)(\d+)(?:\s*,\s*([^,\s]*))?(?:\s*,\s*(\d+))?\s*$")


def rewrite_alignment(text):
    """.p2align 4,,7 -> .p2align 4,0x90,7 (in code; data alignment fill is unaffected
    since only executable sections are patched afterwards)."""
    out = []
    for line in text.splitlines():
        m = _ALIGN.match(line)
        if m and not m.group(3):
            line = m.group(1) + m.group(2) + ",0x90" + ("," + m.group(4) if m.group(4) else "")
        out.append(line)
    return "\n".join(out) + "\n"


def patch_nops(path):
    import capstone
    d = bytearray(open(path, "rb").read())
    shoff = struct.unpack_from("<I", d, 32)[0]
    shentsize, shnum = struct.unpack_from("<HH", d, 46)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for i in range(shnum):
        name, typ, flags, addr, off, size = struct.unpack_from("<IIIIII", d, shoff + i * shentsize)
        if typ != 1 or not (flags & 4) or not size:  # SHT_PROGBITS, SHF_EXECINSTR
            continue
        runs, start, pos = [], None, 0
        code = bytes(d[off:off + size])
        while pos < size:
            ins = next(md.disasm(code[pos:pos + 16], pos), None)
            if ins is None:  # undecodable byte: skip it
                start, pos = None, pos + 1
                continue
            if ins.bytes == b"\x90":
                if start is None:
                    start = pos
            elif start is not None:
                runs.append((start, pos))
                start = None
            pos += ins.size
        if start is not None:
            runs.append((start, size))
        for a, b in runs:
            n = b - a
            while n > 0:
                k = min(n, 15)
                d[off + a:off + a + k] = GAS_NOPS[k]
                a += k
                n -= k
    open(path, "wb").write(bytes(d))


def assemble(src, obj):
    import ziglang
    zig = os.path.join(os.path.dirname(ziglang.__file__), "zig.exe")
    tmp = obj + ".gas.s"
    with open(src, encoding="latin1") as f:
        text = rewrite_alignment(f.read())
    with open(tmp, "w", encoding="latin1", newline="\n") as f:
        f.write(text)
    r = subprocess.run([zig, "cc", "-target", "x86-linux-gnu", "-c", tmp, "-o", obj],
                       stderr=subprocess.PIPE, text=True)
    os.remove(tmp)
    if r.returncode:
        sys.stderr.write(r.stderr)
        return r.returncode
    patch_nops(obj)
    return 0


def main():
    args = sys.argv[1:]
    obj = args[args.index("-o") + 1]
    src = [a for i, a in enumerate(args) if a != "-o" and (i == 0 or args[i - 1] != "-o")][0]
    sys.exit(assemble(src, obj))


if __name__ == "__main__":
    main()
