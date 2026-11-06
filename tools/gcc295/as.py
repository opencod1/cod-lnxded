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


# gas uses the one-byte-shorter %eax form (opcode + imm32) for an ALU op with a symbolic
# immediate; clang uses the generic 81 /r form.
_EAX_OPS = {"add": 0x05, "or": 0x0D, "adc": 0x15, "sbb": 0x1D, "and": 0x25, "sub": 0x2D,
            "xor": 0x35, "cmp": 0x3D, "test": 0xA9}
_EAX_IMM = re.compile(r"^(\s+)(add|or|adc|sbb|and|sub|xor|cmp|test)l \$([^,]+),%eax\s*$")


# gas 2.9 encodes a shift by an explicit $1 as C1 /n ib; clang shortens it to D1 /n.
_SHIFT_EXT = {"rol": 0, "ror": 1, "rcl": 2, "rcr": 3, "shl": 4, "sal": 4, "shr": 5, "sar": 7}
_REG32 = {"eax": 0, "ecx": 1, "edx": 2, "ebx": 3, "esp": 4, "ebp": 5, "esi": 6, "edi": 7}
_SHIFT1 = re.compile(r"^(\s+)(rol|ror|rcl|rcr|shl|sal|shr|sar)l \$1,%(e[a-d]x|e[sd]i|e[sb]p)\s*$")


def rewrite_eax_immediates(text):
    out = []
    for line in text.splitlines():
        m = _EAX_IMM.match(line)
        if m and not re.match(r"^-?(0x[0-9a-fA-F]+|\d+)$", m.group(3).strip()):
            line = "%s.byte 0x%02x\n%s.long %s" % (m.group(1), _EAX_OPS[m.group(2)], m.group(1), m.group(3))
        m = _SHIFT1.match(line)
        if m:
            modrm = 0xC0 | (_SHIFT_EXT[m.group(2)] << 3) | _REG32[m.group(3)]
            line = "%s.byte 0xc1,0x%02x,1" % (m.group(1), modrm)
        out.append(line)
    return "\n".join(out) + "\n"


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


GAS = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                   "toolchain", "gcc295", "lib", "gcc-lib", "i686-pc-linux-gnu", "2.95.2", "as.exe")


def assemble(src, obj):
    """GNU as 2.9.1 (built by build.py) when present, else clang with the fix-ups above."""
    if os.path.exists(GAS) and os.environ.get("GCC295_AS") != "clang":
        # Retail's assembler always gave pushw $imm its 16-bit immediate (66 68 lo hi, all 56 in cod_lnxded),
        # where as 2.9.1 takes the 8-bit form when it fits. g++ emits these for bool arguments.
        with open(src, encoding="latin1") as f:
            text = f.read()
        tmp = None
        if "pushw $" in text:
            tmp = obj + ".pushw.s"
            with open(tmp, "w", encoding="latin1", newline="\n") as f:
                f.write(re.sub(r"\tpushw \$(-?\w+)\n", r"\t.byte 0x66,0x68\n\t.value \1\n", text))
        r = subprocess.run([GAS, "-o", obj, tmp or src], stderr=subprocess.PIPE, text=True)
        if tmp:
            os.remove(tmp)
        if r.returncode:
            sys.stderr.write(r.stderr)
        return r.returncode
    import ziglang
    zig = os.path.join(os.path.dirname(ziglang.__file__), "zig.exe")
    tmp = obj + ".gas.s"
    with open(src, encoding="latin1") as f:
        text = rewrite_eax_immediates(rewrite_alignment(f.read()))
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
