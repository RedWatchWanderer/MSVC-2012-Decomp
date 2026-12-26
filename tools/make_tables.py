#!/usr/bin/env python3
"""Write data/functions.csv and data/globals.csv (maintainers; contributors never need this).

  python3 tools/make_tables.py --pdb c2.x86_amd64.pdb [--older 2005=NAMES.txt] [--older 2008=NAMES.txt]

The names, addresses and object files are facts read from the symbol file Microsoft publishes for this DLL (symbol
server key c2.x86_amd64.pdb/21C28820E2994DDFB2C7B70BFA6D986CD); it holds no types, no local names and no source. Needs
llvm-pdbutil. NAMES.txt lists the function names of an older c2.dll, one per line, from its own public symbol file.

Sizes are the linker's own (section contributions). The profile-guided build moved the rarely run blocks of about
2,000 functions into one area at the end of .text. Each such piece is a contribution without a name; it is given to
every function that jumps into it, by a branch or through a jump table (column `cold`, address:size), or whose scope
table names it: the filter and handler of a __try. The linker kept one copy of identical pieces, so a few belong to
several functions.
"""
import argparse, bisect, collections, csv, os, re, shutil, struct, subprocess, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "lib"))
import target
from target import BASE, DLL, base_name

COLD_START = 0x10255E60          # first contribution after the last named function


def handlers(mem, va, size):
    """The filters and handlers in the scope table of a function that starts with `push n; push table; call
    __SEH_prolog4`: four numbers (the first -2, the second 0), then records of (enclosing level, filter, handler)."""
    code, word = mem[va - BASE:va - BASE + size], lambda a: struct.unpack_from("<I", mem, a - BASE)[0]
    m = re.match(rb"(?:\x6a.|\x68....)\x68(....)\xe8", code, re.S)
    if not m:
        return []
    t, out, i = struct.unpack("<I", m.group(1))[0], [], 0
    if not BASE <= t < BASE + len(mem) - 16 or word(t) != 0xFFFFFFFE or word(t + 4) != 0:
        return []
    while word(t + 16 + 12 * i) == 0xFFFFFFFE or word(t + 16 + 12 * i) < i:
        record = [word(t + 20 + 12 * i), word(t + 24 + 12 * i)]
        if not BASE <= record[1] < BASE + len(mem):     # the next table starts here
            break
        out += record
        i += 1
    return out


def cold_owners(mem, funcs, pieces):
    """{piece: the functions that reach it}. funcs: {address: size}; pieces: {address: size} of the cold area.

    Jump tables stand between or after the code of a function, so they are found first and not read as code. A table
    may have empty entries (cases that cannot occur); it ends at the next table, or where its function's piece does."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    order, starts = sorted(pieces), {}
    code = lambda va, size: md.disasm_lite(mem[va - BASE:va - BASE + size], va)
    word = lambda a: struct.unpack_from("<I", mem, a - BASE)[0]

    def piece(a):
        i = bisect.bisect_right(order, a) - 1
        return order[i] if i >= 0 and a < order[i] + pieces[order[i]] else None

    def reached(va, size, main):
        """Where the code at va jumps to; main: the first and last address of the function's main piece."""
        end, tables, index = va + size, set(), set()
        for _a, _n, m, ops in code(va, size):
            t = re.search(r"(dword|byte) ptr \[\w+(?:\*4)? \+ (0x[0-9a-f]+)\]$", ops) if m in ("jmp", "movzx") else None
            if t and va <= int(t.group(2), 16) < end:
                (tables if m == "jmp" else index).add(int(t.group(2), 16))
        out, data = set(), []
        for t in sorted(tables):
            stop = min([x for x in tables | index if x > t] + [end])
            a = t
            while a + 4 <= stop and (word(a) == 0 or main[0] <= word(a) < main[1] or word(a) >= COLD_START and piece(word(a))):
                out.add(word(a))
                a += 4
            data.append((t, a))
        for t in sorted(index):        # the bytes that say which entry of a table a case uses
            data.append((t, min([x for x in tables | index if x > t] + [end])))
        pos = va                       # read the code again between the tables
        for lo, hi in sorted(data) + [(end, end)]:
            for _a, _n, m, ops in code(pos, lo - pos):
                if m[0] == "j" and ops.startswith("0x"):
                    out.add(int(ops, 16))
            pos = hi
        return out

    heads = {p: {a for a, _n, _m, _o in code(p, pieces[p])} for p in order}
    used = collections.defaultdict(set)
    for va, size in funcs.items():
        todo, seen = [(va, size)], set()
        targets = {h for h in handlers(mem, va, size)}
        while todo:                    # a piece may jump on into another one
            for a in reached(*todo.pop(), (va, va + size)) | targets:
                p = piece(a) if a >= COLD_START else None
                if p and p not in seen and a in heads[p]:
                    seen.add(p)
                    used[p].add(va)
                    todo.append((p, pieces[p]))
            targets = set()
    return used


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--pdb", required=True)
    ap.add_argument("--older", action="append", default=[])
    a = ap.parse_args()
    import pefile
    util = os.environ.get("LLVM_PDBUTIL") or shutil.which("llvm-pdbutil") or sys.exit("set LLVM_PDBUTIL")
    dump = lambda w: subprocess.run([util, "dump", w, a.pdb], capture_output=True, text=True, check=True).stdout
    if "21C28820-E299-4DDF-B2C7-B70BFA6D986C" not in dump("-summary"):
        sys.exit("this symbol file belongs to another c2.dll")
    pe = pefile.PE(DLL, fast_load=True)
    secs = [BASE + s.VirtualAddress for s in pe.sections]
    mem = pe.get_memory_mapped_image()
    mods = {}                      # "ncolor.obj", or "msvcrt.lib:cpu_disp.obj" for what came from a library
    for m in re.finditer(r"Mod (\d+) \| `([^`]*)`:\s*\n\s*Obj: `([^`]*)`", dump("-modules")):
        mod, obj = (x.replace("\\", "/").split("/")[-1] for x in m.groups()[1:])
        mods[int(m.group(1))] = "%s:%s" % (obj, mod.replace("Import:", "")) if obj.lower().endswith(".lib") else mod
    contrib = {}
    for m in re.finditer(r"SC\[[^\]]*\]\s*\| mod = (\d+), (\d+):(\d+), size = (\d+)[^\n]*\n\s*([^\n]*)", dump("-section-contribs")):
        s = int(m.group(2))
        if 1 <= s <= len(secs):
            contrib[secs[s - 1] + int(m.group(3))] = (int(m.group(4)), mods.get(int(m.group(1)), ""), "CNT_CODE" in m.group(5))
    names, data = collections.defaultdict(list), []
    for m in re.finditer(r"S_PUB32 \[size = \d+\] `([^`]*)`\s*\n\s*flags = ([^,]*), addr = (\d+):(\d+)", dump("-publics")):
        s = int(m.group(3))
        if not 1 <= s <= len(secs):
            continue
        va = secs[s - 1] + int(m.group(4))
        if m.group(2).strip() == "function":
            names[va].append(m.group(1))
        elif not m.group(1).startswith("??_C@"):      # string literals are compared by their contents
            data.append((va, m.group(1)))
    named = sorted(names)
    cstarts = sorted(contrib)
    funcs = {}
    for i, va in enumerate(named):
        size, obj, _c = contrib.get(va, (0, "", True))
        if not size:                                   # a second entry point inside a hand-written library function
            size = min([b for b in named[i + 1:i + 2]] + [va + 16]) - va
            j = bisect.bisect_right(cstarts, va) - 1
            if j >= 0 and va < cstarts[j] + contrib[cstarts[j]][0]:
                obj = contrib[cstarts[j]][1]
        funcs[va] = [size, obj, sorted(names[va], key=lambda n: (len(n), n))]
    for va, (size, obj, code) in contrib.items():
        if code and size and va < COLD_START and va not in funcs:
            funcs[va] = [size, obj, []]                # a file-local function: no public name
    pieces = sorted(v for v, (n, _o, code) in contrib.items() if code and n and v >= COLD_START)
    used = cold_owners(mem, {va: f[0] for va, f in funcs.items()}, {p: contrib[p][0] for p in pieces})
    cold = collections.defaultdict(list)
    for p, owners in used.items():
        for o in owners:
            cold[o].append("%08x:%d" % (p, contrib[p][0]))
    rest = [p for p in pieces if p not in used]        # static initialisers and the like: functions of their own
    for p in rest:
        funcs[p] = [contrib[p][0], contrib[p][1], []]
    trained_end = max(cold)
    older = []
    for o in a.older:
        tag, path = o.split("=", 1)
        older.append((tag, {base_name(l.strip()) for l in open(path) if l.strip()}))
    with open(target.FUNCTIONS, "w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["va", "size", "cold", "trained", "object", "older", "names"])
        for va in sorted(funcs):
            size, obj, nn = funcs[va]
            bases = {base_name(n) for n in nn if not n.startswith("??")}
            w.writerow(["%08x" % va, size, " ".join(sorted(cold.get(va, []))), "y" if va <= trained_end else "n", obj,
                        " ".join(t for t, s in older if bases & s), " ".join(nn)])
    with open(target.GLOBALS, "w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["va", "name"])
        for va, n in sorted(data):
            w.writerow(["%08x" % va, n])
    print("%d functions, %d with a cold piece (last at %08x), %d unnamed pieces kept as functions, %d globals"
          % (len(funcs), len(cold), trained_end, len(rest), len(data)))
    print("last split functions:", ["%08x" % v for v in sorted(cold)[-6:]])


if __name__ == "__main__":
    main()
