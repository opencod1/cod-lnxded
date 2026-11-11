"""Try small, meaning-preserving rewrites of one function, one at a time, and report those that make it match.

Register and slot ties often follow the order operands are written in (see docs/porting-notes.md): which
of VectorAdd( a, b, c ) or VectorAdd( b, a, c ), DotProduct( a, b ) or ( b, a ), x == y or y == x. Each
rewrite is applied to one site in the function's text, compiled with match_lnxded.py's analysis, and the
file put back. A rewrite that matches is printed (and kept with --keep); one that keeps the size but
changes nothing is not.

usage:
    python tools/gcc295/mutate.py FILE NAME [--unit SRC] [--keep]
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML

COMMUTATIVE = ("VectorAdd", "DotProduct", "Vec3Add", "VectorAddInternal")


def function_span(text, name):
    """(start, end) of NAME's definition in TEXT, by its header and brace matching."""
    for m in re.finditer(r"^[^\n;#]*\b%s\s*\([^;{]*\)\s*(?:SCR_RAISES\s*)?\{" % re.escape(name), text, re.M):
        i = m.end() - 1
        depth = 0
        while i < len(text):
            c = text[i]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    return m.start(), i + 1
            i += 1
    return None


def split_args(s):
    """split the text of a call's arguments at top-level commas."""
    out, depth, cur = [], 0, ""
    for c in s:
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        if c == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += c
    out.append(cur)
    return out


def call_end(body, i):
    """index just past the ')' matching the '(' at I."""
    depth = 0
    for k in range(i, len(body)):
        if body[k] == "(":
            depth += 1
        elif body[k] == ")":
            depth -= 1
            if depth == 0:
                return k + 1
    return None


def mutations(body):
    """[(label, new body)] for each single rewrite."""
    out = []
    for name in COMMUTATIVE:
        for m in re.finditer(r"\b%s\s*\(" % name, body):
            open_ = m.end() - 1
            end = call_end(body, open_)
            if not end:
                continue
            args = split_args(body[open_ + 1:end - 1])
            if len(args) < 2:
                continue
            a, b = args[0], args[1]
            lead_a = re.match(r"\s*", a).group(0)
            lead_b = re.match(r"\s*", b).group(0)
            new = [lead_a + b.strip() + (a[len(a.rstrip()):]), lead_b + a.strip() + (b[len(b.rstrip()):])] + args[2:]
            out.append(("%s args at %d" % (name, m.start()), body[:open_ + 1] + ",".join(new) + body[end - 1:]))
    # binary operators with simple operands: commutative ones swapped, compares mirrored
    simple = r"([A-Za-z_][\w\.]*(?:->\w+|\[[^\[\]]*\])*|\d[\w\.]*)"
    mirror = {"==": "==", "!=": "!=", "<": ">", ">": "<", "<=": ">=", ">=": "<=", "+": "+", "*": "*", "&": "&", "|": "|"}
    for m in re.finditer(simple + r"\s*(==|!=|<=|>=|<|>|\+|\*|&|\|)\s*" + simple, body):
        a, op, b = m.groups()
        if a in ("if", "while", "return", "else", "case") or op in "&*" and body[m.start(2) - 1:m.start(2)] == "(":
            continue
        pre = body[max(0, m.start() - 1):m.start()]
        post = body[m.end():m.end() + 1]
        if op in "+*&|" and (pre in "*/%-<>" and pre.strip() or post in "*/%[(" and post.strip()):
            continue
        out.append(("%s %s %s at %d" % (a, op, b, m.start()), body[:m.start()] + "%s %s %s" % (b, mirror[op], a) + body[m.end():]))
    # if ( c ) { A } else { B }  ->  if ( !( c ) ) { B } else { A }
    for m in re.finditer(r"\bif\s*\(", body):
        cend = call_end(body, m.end() - 1)
        if not cend:
            continue
        rest = body[cend:]
        ws = re.match(r"\s*\{", rest)
        if not ws:
            continue
        a_open = cend + ws.end() - 1
        a_close = block_end(body, a_open)
        if a_close is None:
            continue
        el = re.match(r"\s*else\s*\{", body[a_close:])
        if not el:
            continue
        b_open = a_close + el.end() - 1
        b_close = block_end(body, b_open)
        if b_close is None:
            continue
        cond = body[m.end():cend - 1].strip()
        new = (body[:m.start()] + "if ( !( %s ) ) " % cond + body[b_open:b_close] + " else " +
               body[a_open:a_close] + body[b_close:])
        out.append(("invert if at %d" % m.start(), new))
    return out


def block_end(body, i):
    """index just past the '}' matching the '{' at I."""
    depth = 0
    for k in range(i, len(body)):
        if body[k] == "{":
            depth += 1
        elif body[k] == "}":
            depth -= 1
            if depth == 0:
                return k + 1
    return None


def status(path, name, retail):
    for u in ML.analyse([path], ML.FLAGS, retail, None):
        for n, b, m, pc, st in u.rows:
            if n == name or n.startswith(name + "__"):
                return st, len(b)
    return "gone", 0


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    keep = "--keep" in sys.argv
    unit = os.path.abspath(sys.argv[sys.argv.index("--unit") + 1]) if "--unit" in sys.argv else None
    if unit:
        args.remove(sys.argv[sys.argv.index("--unit") + 1])
    path, name = os.path.abspath(args[0]), args[1]
    unit = unit or path
    raw = open(path, "rb").read()
    text = raw.decode("latin1")
    span = function_span(text, name)
    if not span:
        raise SystemExit("definition of %s not found in %s" % (name, path))
    a, b = span
    body = text[a:b]
    retail = ML.Retail()
    base = status(unit, name, retail)
    print("as is: %s %d; %d rewrites to try" % (base[0], base[1], len(mutations(body))))
    found = None
    try:
        for label, new in mutations(body):
            open(path, "wb").write((text[:a] + new + text[b:]).encode("latin1"))
            st, size = status(unit, name, retail)
            if st == "match":
                print("MATCH:", label)
                found = new
                break
            if st != base[0] or size != base[1]:
                print("  %-40s %s %d" % (label[:40], st, size))
    finally:
        if found and keep:
            open(path, "wb").write((text[:a] + found + text[b:]).encode("latin1"))
        else:
            open(path, "wb").write(raw)
    if not found:
        print("no single rewrite matched")


if __name__ == "__main__":
    main()
