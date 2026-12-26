# RdrGetTuples (0x10129be0): where it stands

Nobody holds this function: claim it like any other. It has 16,731 bytes in two pieces, 719 blocks and about 4,500
instructions. State on 2026-12-26:

| build | blocks with the original's instructions | also its registers and stack slots |
|---|---|---|
| `gettuples_ltcg.txt` with `lines.txt` forced | 633 of 719 | 566 |
| `src/reader/gettuples.cpp`, plain | 82% of the instructions (`check.py`) | |

Block order is not counted in the table and has not been worked on. Nothing here is proven yet.

## The files

* `src/reader/gettuples.cpp`: the source to finish.
* `gettuples_ltcg.txt` here: the same function built with `/GL` and `/LTCG`. It adds bodies for a few callees (below) and
  callers with other arguments, because the link otherwise drops arguments the original passes. The variable called
  `tuple` in `src/` is `converted` here, since the lines name it so.
* `lines.txt`: 288 c2force lines for that file: a guessed profile (`counts`), registers, slots, 3 `conv`, 3 `order`.
  The numbered names (`t16277`) change with every source edit, so the lines fit this file only.

To build it with c2scope 28171459 or later beside this repository:

```python
import os, shutil, sys
sys.path[:0] = ["../c2scope/tools", "tools", "tools/lib"]
import prove_layout as P
P.load(".")
lines = open("docs/handoff/10129be0/lines.txt").read().split("\n")
os.makedirs("work/scratch/handoff", exist_ok=True)
shutil.copy("docs/handoff/10129be0/gettuples_ltcg.txt", "work/scratch/handoff/gettuples.cpp")
log, code = P.compile_(".", "work/scratch/handoff/gettuples.cpp", [l for l in lines if l], "work/scratch/handoff/out")
print(code)
```

## What is known

* **Over 10,000 tuples.** Above that, `ComputeAddressTaken` (0x1010be60) keeps a single class of pointed-to memory. The
  original is above it. The two accessors `Block` and `State` are there for that; making them simpler goes below it.
* **One variable, `tuple`, serves many cases**: the labels of `P1_BRTRUE`, `P1_BRFALSE` and `P1_GOTO`, the switch value,
  the width of a bit field, the offset of `P1_ADD_IF_NOT_NULL`, `P1_SUB_BASE` and the unused return value. The store to
  `[esp+0x18]` shows it. `P1_LABEL` has a variable of its own.
* **Repeated loads** come from accessors that return through a reference with an `__assume` (`SymbolOf`, `NextOf`).
* **Known callees.** After `Tuple::InsertListAfter` the original still uses edx, after `Tuple::Unlink` ecx: that needs
  their bodies in the file. `Tuple::MakeTmpIntrinsic` and `RdrEntry` get junk for arguments they do not read.
* **No `volatile`**: one such access anywhere keeps variables from sharing stack slots.
* **Cold blocks** are those with a count of exactly 0. Case counts are the `v@ID` keys of the `counts` lines.
* The node's operator is in edx at the big switch (0x10129d18). One line for that fixed ten blocks.
* Judge a source change twice, plain and with the lines carried over: a local pointer to the thread's state looked better
  plain and was worse forced, and `P1_GOTO` was the other way round.

## What did not work

* The copy loop at 0x1012b4c5 (one pointer and a difference): increments in either order, an index, a second pointer.
* 0x1012acf2: the original keeps the address of the thread's state over the first call of `TypeSystem::GetType`. Every mix
  of the accessors was tried.
* `tuple` for the end of a call's code (0x1012b882), though the original stores it there: 603 blocks instead of 633.

## What is left

1. The blocks below, where the instructions differ or a neighbour's code stands in the block. Some differ only by
   where a block ends or which copy of a shared ending is kept, which belongs to the block order.
2. Registers and slots of 67 more blocks.
3. Block order, then the proof. For it `tools/lib/linked.py` has to look for the cold piece in `.text$zy` only, and to
   compare thread variables by their offset. The c2scope version the check uses has to know the `cK@ID` keys (28171459).

Blocks that differ:

```
10129be0 10129c78 10129cde 10129f2e 10129f36 10129f41 1012a06b 1012a072 1012a40e 1012a77b 1012ab8b 1012ac4e
1012acf2 1012b081 1012b4c5 1012b4cb 1012b4d0 1012b531 1012b564 1012b58d 1012b748 1012b91f 1012b933 1012bb3b
1012bb72 1012bd40 1012be2e 1012bf5f 1012c23e 1012c381 1012c3a6 1012c68c 1012c9b4 1012ca53 1012ca6f 102b56dd
102b57b0 102b583e 102b5962 102b5a22 102b5a89 102b5b78 102b5b87 102b5bce 102b5d63 102b6057 102b60c2 102b6144
102b62b1 102b62b5 102b6305 102b6309 102b6324 102b64be
```
