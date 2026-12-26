#!/usr/bin/env python3
"""Build a function and compare it with the original.

  python3 tools/check.py 0x101d6c70            the function with that marker in src/ (a name works too)
  python3 tools/check.py src/misc/swap.cpp     every function marked in that file
  python3 tools/check.py 0x101d6c70 --record   also write the result into the marker (for an open one: how close, 36%)
  python3 tools/check.py 0x101d6c70 --try      if it is not exact, try the other ways to build it
  python3 tools/check.py 0x101d6c70 --file work/scratch/a.cpp      build that file instead (it needs no marker)

EXACT   every byte is the original's, and every address, call and thread-local offset means the same thing
LAYOUT  the same instructions, operands and branches; only where the blocks stand differs (docs/acceptance.md)
DIFFERS the first difference, then both listings side by side (yours on the right)
"""
import argparse, collections, difflib, os, re, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "lib"))
import build, compare, markers, target
from target import ROOT


def pick(image, objs, f):
    """The compiled function that stands for f: by its public name, or by a name that states the address."""
    for n in f.names:
        if n in objs.functions:
            return objs.functions[n]
    for n, c in objs.functions.items():
        if target.address_in_name(n) == f.va:
            return c
    return None if f.names else start_up(image, objs, f)


def start_up(image, objs, f):
    """The function that fills a global when the program starts, `dynamic initializer for 'x'` (??__Ex@@YAXXZ): it has no
    public name, and the compiler names ours after the variable. So it stands for a nameless f that refers to x: the
    variable of the file with the most of f's references in it or behind it, up to the next one. This only chooses what
    to compare: every byte and every address of it is checked like those of any other function."""
    ours = {}
    for n, c in objs.functions.items():
        if n.startswith("??__E"):
            x = n[5:].split("@@")[0]
            va = target.address_in_name(x) or next((a for m, a in image.addr.items() if m.startswith("?%s@@3" % x)), None)
            if va:
                ours[va] = c
    votes = collections.Counter()
    for r in image.relocs(f.va, f.size):
        below = [va for va in ours if va <= image.dword(r)]
        if below:
            votes[max(below)] += 1
    return ours[votes.most_common(1)[0][0]] if votes else None


REG = re.compile(r"\b(?:[re]?(?:ax|bx|cx|dx|si|di|bp|sp)|[abcd][lh]|[sd]il|r(?:8|9|1[0-5])[dwb]?|[xy]mm\d+|st\(\d\))\b")


def closeness(image, f, code):
    """How close an open function is, in percent: the share of the original's instructions that are also in ours, as a
    multiset, with register names, memory displacements, branch targets and the branch condition left out. Order and
    block placement are left out too: they follow from choices c2 makes (forced lines, block order), and a function that
    differs only in them is `layout` or `forced` already. Cold pieces count with the rest. tools/ci/gate.py counts a
    function that gets closer."""
    a = lines(image, image.bytes(f.va, f.size), f.va)
    for va, n in f.cold:
        a += lines(image, image.bytes(va, n), va)
    b = lines(image, code.bytes, f.va, code.rel, [p[2] for p in getattr(code, "pieces", [])])

    def key(l):
        x = re.sub(r"\s*;.*", "", l)
        x = re.sub(r"^j(?!mp)\w+\s+0x[0-9a-f]+$", "jcc L", x)
        x = re.sub(r"^(jmp|loop\w*|call)\s+0x[0-9a-f]+$", r"\1 L", x)
        x = REG.sub("r", x)
        return re.sub(r"[+-] 0x[0-9a-f]+\]", "+ N]", x)
    ka, kb = collections.Counter(key(x) for x in a), collections.Counter(key(x) for x in b)
    return 100 * sum((ka & kb).values()) // max(sum(ka.values()), 1)


def judge(image, f, code):
    """('exact'|'layout'|'differs', problems)"""
    e = compare.exact(image, f, code)
    if not e:
        return "exact", []
    l = compare.layout(image, f, code)
    return ("layout", e) if not l else ("differs", e[:1] + l if e else l)


def instructions(image, raw, va, rel=None, starts=()):
    """The instructions of raw, without its switch tables. An instruction never begins with an address, so an address
    where one should begin is a jump table; the byte table that can follow it has none. The code goes on at the next
    known block: a branch or table target, or one of `starts` (offsets of the cold pieces of a build)."""
    known, o = set(starts), 0
    here = lambda k: va + k in image.rel if rel is None else k in rel
    while o < len(raw):
        if not here(o):
            i = next(compare.MD.disasm(raw[o:o + 16], va + o, 1), None)
            if i:
                yield i
                if i.mnemonic[0] == "j" and i.op_str.startswith("0x") and not any(here(k) for k in range(o, o + i.size)):
                    known.add(int(i.op_str, 16) - va)
                o += i.size
                continue
        while o + 4 <= len(raw) and here(o):
            if rel is None:
                known.add(image.dword(va + o) - va)
            o += 4
        o = min((k for k in known if o <= k < len(raw)), default=len(raw))


def lines(image, raw, va, rel=None, starts=()):
    out = []
    for i in instructions(image, raw, va, rel, starts):
        ops, o = i.op_str, i.address - va
        if rel is None:
            for k in range(i.size - 3):
                if i.address + k in image.rel:
                    t = image.dword(i.address + k)
                    ops = ops.replace(hex(t), short(compare.Names(image).at(t)))
            if i.bytes[0] in (0xE8, 0xE9) and image.by_va.get(int(i.op_str, 16)):
                ops = short(image.by_va[int(i.op_str, 16)].name)
        else:
            s = [rel[k][1].name for k in range(o, o + i.size) if k in rel]
            if s and i.bytes[0] in (0xE8, 0xE9):
                ops = short(s[0])
            elif s:
                ops += "  ; " + ", ".join(short(x) for x in s)
        out.append("%-6s %s" % (i.mnemonic, ops))
    return out


def short(n):
    return target.base_name(n) if not n.startswith("??") and "@std@@" not in n else n[:60]


def show(image, f, code, limit=400):
    a = lines(image, image.bytes(f.va, f.size), f.va)
    for va, n in f.cold:
        a += ["-- cold piece at %08x" % va] + lines(image, image.bytes(va, n), va)
    b = lines(image, code.bytes, f.va, code.rel, [p[2] for p in getattr(code, "pieces", [])])
    key = lambda l: [re.sub(r"0x1[0-9a-f]{7}|  ;.*", "", x) for x in l]
    n = 0
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, key(a), key(b), autojunk=False).get_opcodes():
        for k in range(max(i2 - i1, j2 - j1)):
            x = a[i1 + k] if i1 + k < i2 else ""
            y = b[j1 + k] if j1 + k < j2 else ""
            print("%s %-52s %s" % (" " if tag == "equal" else "|", x[:52], y[:70]))
            n += 1
            if n >= limit:
                print("  ... (%d instructions against %d)" % (len(a), len(b)))
                return


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", nargs="+", help="addresses, names or source files")
    ap.add_argument("--record", action="store_true")
    ap.add_argument("--try", dest="other", action="store_true")
    ap.add_argument("--file", help="an experiment outside src/ that defines the function")
    ap.add_argument("--quiet", action="store_true", help="no listings")
    a = ap.parse_args()
    image = target.Image()
    marks, problems = markers.read()
    for p in problems:
        print(p)
    todo = []
    for w in a.what:
        p = os.path.relpath(os.path.abspath(w), ROOT).replace(os.sep, "/")
        if os.path.isfile(w):
            mine = [va for va, m in marks.items() if m[2] == p]
            if not mine:
                sys.exit("%s has no marker line (`// @ 0x1018b490 open`)" % p)
            todo += sorted(mine)
        else:
            f = image.find(w)
            if a.file:
                marks[f.va] = ("open", "", os.path.relpath(os.path.abspath(a.file), ROOT).replace(os.sep, "/"))
                a.record = False
            if f.va not in marks:
                sys.exit("no file in src/ has a marker for 0x%08x: run `python3 tools/task.py 0x%08x`" % (f.va, f.va))
            todo.append(f.va)
    bad = 0
    for va in todo:
        f, (state, note, path) = image.by_va.get(va), marks[va]
        if not f:
            print("0x%08x: no function starts there" % va); bad += 1
            continue
        try:
            objs = build.build(path)
        except build.BuildError as e:
            print("%s does not build:\n%s" % (path, e)); bad += 1
            continue
        code = pick(image, objs, f)
        if not code:
            print("0x%08x %s: %s compiles no function of that name. It has: %s"
                  % (va, f.name, path, ", ".join(sorted(objs.functions)[:12]))); bad += 1
            continue
        verdict, why = judge(image, f, code)
        print("%-7s 0x%08x %s (%d bytes, %s)" % (verdict.upper(), va, short(f.name), f.total, path))
        if verdict != "exact" and a.other:
            for ltcg in (False, True):
                for extra in ([], ["/O2"], ["/Ob1"]):
                    try:
                        c = pick(image, build.build(path, ltcg, extra), f)
                    except build.BuildError:
                        continue
                    v, _w = judge(image, f, c) if c else ("missing", [])
                    print("        %-8s with %s" % (v, " ".join((["ltcg"] if ltcg else ["no ltcg"]) + extra)))
        if verdict != "exact":
            for w in why[:6]:
                print("        " + w)
        if verdict == "differs":
            bad += 1
            near = closeness(image, f, code)
            print("        %d%% of the original's instructions are in ours (order, registers and offsets left out)%s"
                  % (near, "" if markers.percent(note) is None else "; the marker says %d%%" % markers.percent(note)))
            if a.record and state == "open":
                markers.set_state(os.path.join(ROOT, path), va, "open", ("%d%% %s" % (near, markers.without_percent(note))).strip())
            if not a.quiet:
                show(image, f, code)
        elif a.record:
            if not (state == "forced" and verdict != "exact"):        # proven already (tools/ci/gate.py)
                markers.set_state(os.path.join(ROOT, path), va, verdict)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
