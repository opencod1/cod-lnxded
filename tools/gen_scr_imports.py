"""Generate game_mp/g_scr_imports_lnxded.{h,c} from g_local.h's 102 import pointers."""
import re, os
SRC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "src", "game_mp")
lines = open(os.path.join(SRC, "g_local.h"), encoding="latin1").read().replace("\r\n", "\n").split("\n")
start = next(i for i, l in enumerate(lines) if "( *Scr_GetBool )" in l)
end = next(i for i, l in enumerate(lines) if "( *MT_Free )" in l)
decls = lines[start:end + 1]
assert len(decls) == 102, len(decls)

# retail forwarder arities for the unprototyped imports (game.mp.i386.so.c)
RETAIL_ARGS = {
    "Scr_GetAnimTree": 1, "Scr_GetConstIString": 1, "Scr_GetFunc": 1, "Scr_AddAnim": 1,
    "Scr_AddIString": 1, "Scr_BeginLoadAnimTrees": 0, "Scr_AddExecThread": 2,
    "Scr_IsThreadAlive": 1, "Scr_ErrorWithDialogMessage": 2, "Scr_Init": 2,
    "Scr_Shutdown": 0, "Scr_Abort": 0, "Scr_GetChecksum": 1, "Scr_HasSourceFiles": 0,
    "Scr_SaveSource": 1, "Scr_LoadSource": 1, "Scr_SkipSource": 1, "Scr_SavePre": 1,
    "Scr_SavePost": 1, "Scr_SaveShutdown": 0, "Scr_LoadPre": 2, "Scr_LoadShutdown": 0,
    "Scr_ConvertThreadToSave": 1, "Scr_ConvertThreadFromLoad": 1, "Scr_NotifyId": 3,
    "Scr_CreateCanonicalFilename": 1, "Scr_GetAnims": 1,
}
# forwarders retail names differently from the slot
FWD_NAME = {"SL_ConvertToStringImport": "SL_ConvertToString"}
NO_FORWARDER = {"Scr_Unused36", "Scr_Unused37", "Scr_Unused4B", "Scr_Unused4E"}

# Retail's own types, from the forwarders' code (movzbl/movzwl argument loads, movzwl after
# the call, retl $4 for a struct returned in memory). Vanilla's names for two slots are
# swapped: retail Linux's G_InitGame calls Scr_InitSystem( 1, level.time ) and then
# Scr_AllocGameVariable(), and those are the forwarders' names in .dynsym.
SLOT_RENAME = {"Scr_AllocGameVariable": "Scr_InitSystem", "Scr_InitSystem": "Scr_AllocGameVariable"}
RETAIL_TYPES = {
    "Scr_InitSystem": ("void", "int classnum, int time"),
    "Scr_AllocGameVariable": ("void", "void"),
    "Scr_FindAnimTree": ("scr_animtree_t", "const char *treeName"),
    "Scr_GetAnimTree": ("scr_animtree_t", "unsigned int num"),
    "Scr_GetConstIString": ("unsigned short", "unsigned int num"),
    "Scr_IsThreadAlive": ("int", "unsigned short thread"),
    "Scr_ConvertThreadToSave": ("unsigned short", "unsigned short thread"),
    "Scr_ConvertThreadFromLoad": ("unsigned short", "unsigned short handle"),
    "Scr_NotifyId": ("void", "unsigned short id, unsigned short event, unsigned int paramcount"),
    "Scr_CreateCanonicalFilename": ("unsigned short", "const char *filename"),
    "Scr_FreeScripts": ("void", "unsigned char sys"),
    "Scr_ShutdownSystem": ("void", "unsigned char sys"),
    "Scr_IsSystemActive": ("int", "unsigned char sys"),
    "SL_GetString": ("unsigned short", "const char *string, unsigned char user"),
    "SL_GetLowercaseString": ("unsigned short", "const char *string, unsigned char user"),
}

rx = re.compile(r"extern\s+(.+?)\(\s*\*\s*(\w+)\s*\)\s*\((.*)\);\s*$")
entries = []
for l in decls:
    m = rx.match(l)
    assert m, l
    ret, name, args = m.group(1).strip(), m.group(2), m.group(3).strip()
    name = SLOT_RENAME.get(name, name)
    ret, args = RETAIL_TYPES.get(name, (ret, args))
    entries.append((ret, name, args))

def split_args(a):
    out, depth, cur = [], 0, ""
    for ch in a:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur.strip()); cur = ""
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out

def arg_name(a):
    m = re.search(r"\(\s*\*\s*(\w+)\s*\)", a)
    if m:
        return m.group(1)
    return re.findall(r"\w+", a)[-1]

H = []
H.append("""#ifndef __G_SCR_IMPORTS_LNXDED_H__
#define __G_SCR_IMPORTS_LNXDED_H__

typedef struct scrImports_s {""")
for ret, name, args in entries:
    H.append(f"\t{ret:<14} ( *{name} )( {args} );".replace("(  )", "()"))
H.append("} scrImports_t;")
H.append("")
H.append("extern scrImports_t scr_imports;")
H.append("")
H.append("/* the forwarders (unprototyped where the import is) */")
for ret, name, args in entries:
    if name in NO_FORWARDER:
        continue
    if args == "":
        H.append(f"int {name}();")
    else:
        H.append(f"{ret}{'' if ret.endswith('*') else ' '}{FWD_NAME.get(name, name)}( {args} );")
H.append("")
H.append("#define Scr_Import_AddStruct    Scr_AddStruct")
H.append("#define Scr_Import_ResetTimeout Scr_ResetTimeout")
H.append("")
H.append("#endif /* __G_SCR_IMPORTS_LNXDED_H__ */")

C = []
C.append("""#include "g_local.h"

scrImports_t scr_imports;
""")
for ret, name, args in entries:
    if name in NO_FORWARDER:
        continue
    if args == "":
        n = RETAIL_ARGS[name]
        params = ", ".join(f"int a{i + 1}" for i in range(n)) or "void"
        call = ", ".join(f"a{i + 1}" for i in range(n))
        ptype = "int ( * )( " + (", ".join(["int"] * n) or "void") + " )"
        C.append(f"int {name}( {params} ) {{\n\treturn ( ( {ptype} )scr_imports.{name} )( {call} );\n}}\n")
    else:
        al = split_args(args)
        names = [] if al == ["void"] else [arg_name(a) for a in al]
        call = ", ".join(names)
        body = f"scr_imports.{name}( {call} );".replace("(  )", "()")
        if ret.replace(" ", "") != "void":
            body = "return " + body
        sig = f"{ret}{'' if ret.endswith('*') else ' '}{FWD_NAME.get(name, name)}( {args} )"
        C.append(f"{sig} {{\n\t{body}\n}}\n")

open(os.path.join(SRC, "g_scr_imports_lnxded.h"), "w", newline="\n").write("\n".join(H) + "\n")
open(os.path.join(SRC, "g_scr_imports_lnxded.c"), "w", newline="\n").write("\n".join(C) + "\n")
print("generated", len(entries))
