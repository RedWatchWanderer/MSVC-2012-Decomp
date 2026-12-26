# From a difference to the source that removes it

Only what somebody saw happen with this compiler. Add to it: the construct, what it compiled to, the function that
shows it.

## Which options

* Code that is compiled for size has `push 8 / pop eax` for a small constant, `and [mem], 0` for zero, `or eax, -1`,
  `leave`. That is `/O1`, the default here, and it is the larger part of the DLL, the profiled functions included.
* `mov ecx, 9` for a small constant argument where `/O1` gives `push 9 / pop ecx`: the profile had the function
  compiled for speed. `// build: /O2` (`LgoEvaluateZero`).
* Functions with stack arguments start with `push ebp / mov ebp, esp` although they hardly need it: `/Oy-`.
* No SSE: floating point is x87 (`/arch:IA32`).

## Calls and the whole-program link

* If LTCG turns a virtual `__stdcall` method's `ret 8` into a plain `ret`, give the owner of the
  embedded interface an out-of-line constructor in the same file. In `utccom/link_factories.cpp`,
  removing just the definitions of `CObjectContrib::CObjectContrib` and `CC2::CC2` lost the stack
  convention in `PbContentsRO`, `SzSectionName` and `EnumExternalFilenames`. With them, all three
  matched with block order alone forced. Emitting the interface vtables appears to be what keeps
  LTCG from changing how callers pass the arguments.

* `UtcCOMReportWarning` (`0x10194460`) and the three wrappers at `0x10224ef0` through `0x10224f30`
  reserve twelve bytes with `sub esp, 0xc`. With `ltcg /Ob1`, keeping both `UtcCOMReportError` and
  `CLinkError::Set` in the file gives that sequence even when passing literal zeros. The second 64-bit
  value and the final 32-bit value are forwarded to `Set`, which reads neither.
* With `ltcg /Ob1`, check which arguments are constant across **all** the callers in the file. With only
  `InsertBefore` callers of `MakeTmpIntrinsic`, the call at `0x10175e70` pushed `ecx` for the callback.
  Adding `MdmGetTlsArrayBase`, which passes `InsertListAfter`, restored `push InsertBefore`. Likewise,
  including the four-source call shape from `LoMBAssign` restored `push 0` for the fourth source at
  `0x10178ed0`. Both wrappers then matched exactly. The same holds for `TupleType::Init` in
  `MscHandleBlockIntrinsic` (0x1016dba0, `ltcg /Ob1`): a second caller passing a different base type
  (`FloatType`) stops the link from folding the constant base type away.
* In `MdmGetTlsArrayBase` (`0x10252ff0`), keep the choice between `0xb9f` and `0xb9e` in an `unsigned`
  until the call, even though the parameter is `unsigned short`. A short local added `movzx eax, ax`
  between `add eax, 0xb9e` and `push eax`; the wider local matched.
* In `Tuple::MakeUserVar` (`0x10103340`), passing `SymExtractOpcode[s->storage]` directly to `MakeSym`
  copied the type through `edx` before the opcode lookup. Naming the opcode in a local put the lookup
  first and made the compiler save `esi` for the stack copy, matching the original.

* `push ecx` where an argument belongs (nothing was computed for it): the whole-program link knows that the callee does
  not read it. Needs `// build: ltcg` and the callee in the same file.
  Without either, `--force conv:CALLEE=dead=N` drops the argument in a plain build (`SsaOptKillWithRegSet`, 0x101e5ff0;
  `LurInvariantSrc`, 0x1004b070; `LurStrengthReductionNewInstr`, 0x1004b920). The offsets of thread-local variables stay
  right that way. The count starts at 0, and a hidden pointer for a returned struct is argument 0
  (`WvmAttachTypeSigSym`, 0x101f62c0: `p2type`). The same line removes a `sub esp, N` that stands where the last
  arguments would be pushed (`CgiStos`, 0x1024f130; `CgiMwait`, 0x1024da40).
* A call as an argument of another call (`MakeUnary(..., MakeIntConst(...), InsertBefore, t)`) is made after the later
  arguments are pushed (`PogoMdLowerMultiProbe`, 0x1021e000; `PogoMdPassProbeCookie`, 0x1021e4a0). With the inner result
  in a named local they are pushed after the inner call (`PogoMdInlinePathProbeThunk`, 0x1021ddc0;
  `PogoMdLowerPathProbe`, 0x1021e050).
* With `ltcg /Ob1 /EHs-c-`, defining `_Tree_alloc`'s constructor inside the class inlined it into
  `WorkQueue::WorkQueue` (`0x100f2eb0`, 39 bytes). Moving the same definition outside the class, still in
  the same file, kept the call and gave the original 27 bytes, including `push ecx` for the unused allocator.
* Library members (`set`, `map`, `vector`, `list`, `pair` from the compiler's own headers) that keep constructors,
  `allocate`, `operator!=` or `less::operator()` as calls where the build inlines them, with `push ecx` for an argument:
  the source is right. Keep the callee out of line (`inline:PATH=no`, the path from `inlinelog:`) and drop what it does
  not read (`conv:CALLEE=dead=N`, the last part of that path; `this` is argument 0). About twenty functions are proven
  that way, among them `make_pair` (0x10166d60), `set::insert` (0x1018bf10, `_Insert_nohint` with dead=2) and `distance`
  (0x10136e40).
  - A member called for a temporary that dies right after it (`_Tidy` in 0x10166d60) disappears although it is not
    inlined, as c2 sees that the body does nothing else. Declare its specialisation without a body.
* A function that takes its arguments from the stack where the link passes ours in registers: something calls it through
  a pointer. Put its address into a table in the file (`_FMadd`, `_FMsub`, `_FMmul` and `_FMdiv`, 0x100f3860, 0x100f6eb0,
  0x100f38b0, 0x100f3400).
  - The same four push a later `int` parameter after the `double` before it, and align their frame. `// build: ltcg /O2`
    gives both: the link orders the stack parameters of a callee (`_FMput`) when all its callers have an aligned frame.
    `speed off` then brings back the short instructions.
* `call dword ptr [...]` straight to an imported function such as `free`: the whole-program link does that; a plain
  compile calls a thunk.

* Which registers a callee leaves alone decides its caller's code, and a stand-in callee in the `// build: ltcg` file
  sets them (`LoptCombineInductionVariables`, 0x10159a80). The original saves `loop` in esi over the first call and
  reloads ecx, but not edx, for the second. A stand-in that touched neither register let the build tail-jump to the
  second callee (25 bytes, not 45). One that works on its first parameter and leaves edx alone gives the original:
  `unsigned bits = (unsigned)loop >> 5; return flag && (bits & 1) != 0 && ...`. The same in `NColRemovePlaceholders`
  (0x1018a510): a `Tuple::Remove` that frees the tuple (it calls `Free`) makes the build keep `next` in esi over the
  call; one that keeps ecx made the walk run in eax.
* The same for a caller that relies on a register its callee only reads: put a body for the callee into the caller's
  `// build: ltcg` file, under the callee's own name and access, kept a call (`__declspec(noinline)`). `BpLoopBranchHeuristic`
  (0x100830a0) calls `BpIsExitBlock` twice without reloading ecx, `PtInlFindInlineeTail` (0x1017f5b0) reads `blk` from edx
  after `GrInitUnvisited2`, `MsOpmul` (0x1004da60) jumps to its second call of `MsGenMulShift` after `Tuple::SwapSrcs`,
  and `CallGraph::EdgeIterator::operator++` (0x101b5ef0) calls `SetLast` after `increment` with no `mov ecx` in between.
  What the body does decides it, so write it to leave the register alone: a range test (`op >= 0x5b9 && op <= 0x5c0`)
  took ecx as its scratch and the caller copied its argument to edx (`SzoInstrSrc2HiGarb`); one compare did not. The
  caller relies only on what the callee does not write: `FindSrcSym`'s own body (`src/tuple/findsrcsym.cpp`) uses ecx
  and leaves edx, which gives `PpDstUsedInAddr` (0x100e8610), `FindNextUseBB` (0x101e74d0, byte-exact with it) and
  `LoptUseOrDefInRange` (0x101a6330) their registers. Try the callee's matched body before a stand-in. `increment` is private in the original (`?increment@EdgeIterator@CallGraph@@AAEXXZ`);
  declared public it is another function, and the check says so. With the registers right the first three are layout
  functions, which `prove_layout.py` proves (`0,8,9,1,3,6,7,2,4,5`, `0,6,1,2,3,4,5,7`, `0,1,2,3,7,8,4,5,6`). A
  conditional tail jump out of the function is refused by the check (`tools/lib/compare.py`), to an extern as to the
  stand-in, so `ECGIsCopyInstruction` (0x101ae420) and `SzoInstrSrc2HiGarb` (0x101430e0) stay open.
  `GoptCanonMbAssign` (0x10197160) needs `InDPStubProcessing` there, to keep the type in edx over the call.
  `LoptCalcLoopCount` (0x1015d1e0) needs `LoptLoopTailCompare`, which stores through an address it is given and does
  not keep it: the caller then holds that local in ebx over later calls, and its stack slot is free for another value.
  The same link-time fact (that the callee does not keep an address it is given, or writes no memory) also lifts
  memory edges for the scheduler, lets locals share slots, keeps an address-taken value in a register across the call,
  or avoids spilling a read. Proven with `__declspec(noinline)` matched callee bodies in `// build: ltcg` files:
  `InlCollectBlockCmpInfo` (0x10083ba0: `Tuple::FindPrev` keeps `dl`, while `InlParamBasedSrc`,
  `InlParamBasedLeafHelper`, `Tuple::FindUse` and `Tuple::FindDef` stop `&sym`, `&invert` and the two out-operands
  from escaping, fixing store/load order and slot sharing), `FgCodeMotion` (0x10048d90: `FgRemoveJumpToNextInstr`
  lets the kind load pass the store of `following`), `RdrQuestionOp` (0x10112720: `ooTypeIsVoid` with `ooFindType`
  and `ooHashToken` keeps `value1` in `edi`, where `noalias` alone was not enough), `PtInlFinishRemainder` (0x1017e630:
  `Tuple::FindDstSym` lets `sym` be reloaded instead of spilled), `WvmEliminateTmps` (0x100f10d0: `SymSetAddrTaken`,
  `Tuple::Remove` and `WvmGetQuestionOpDef` show that `s->use` and `s->firstDef` are unchanged),
  `CreateLocalTI2TypeMap` (0x10135880: `SbvNextEx` shows `pos` does not escape, so both halves of `bits` load before
  either stores) and `makeEA` (0x100c2d20: `get_mod` drops its unread first argument and keeps `&size` from escaping).
  (Controls removed each body and broke the match or walk.)
* When a local whose address goes to a callee fails to share a stack slot (`cjoin` refused with `LiveOnDef`) or is
  reloaded after later calls, try `__declspec(noalias)` on the callee's declaration first, after checking its matched
  body to be sure it does not keep the address. Proven (each control broke the proof or moved slots when removed):
  `RefCounting::TryCreateRefInstrFromCall` (0x100ba400: `CopySdsuLeaf`, `FindReturnUserVar`), `RdrTopStackDst`
  (0x1014a330: `RdrTupStackPush`, `RdrQuestionOp`, `SduReplicateDeftree`, frame 0x14 to 0xc), `RdrPragma` (0x100bdf30:
  `RdrTupStackPush`, 7 bytes), `PtInlFinishRemainder` (0x1017e630: `PtInlDeleteBlock`, `PogoGetProfileCount`, frame
  0x38 to 0x28; whether those two strictly satisfy `noalias` was not verified in full) and `OptPureExpr` (0x100ab090:
  `OptBitfieldStores`, 8 places). Where the caller also relies on which registers or memory a callee leaves alone
  (as in `RdrQuestionOp`, 0x10112720, for `ooTypeIsVoid`), `noalias` is not enough and the callee's body under
  `// build: ltcg` is needed instead.

## Loops and conditions

* When a list walk tests the head instead of the cursor copied from it, keep both names in the
  source and check copy propagation at the first test with `flowlog:`. In `freelst` (`0x10060090`),
  holding layout and speed fixed, `copyprop L6#1 off` changed `test edi, edi` to `test eax, eax`
  and moved the cursor copy before the zeroing of the previous pointer. That resolved the last five
  differing bytes. The site number depends on the function. `ItfMovableInRange` (`0x100dd090`) is a second case:
  `copyprop L18#2 off`.
  First try the walk with no second name at all, since the source may be the plain one:
  `for (prev = list; prev->nextList; prev = prev->nextList) ;` in `InsertByBenefit` (0x101b9fd0),
  `for (; *link; link = &(*link)->next) if ((*link)->num == num) break;` in `NColRemoveFromTupList` (0x1009adf0) and
  `while (p[1]) ++p;` in `tailmatch` (0x101edc20). Each had needed a `copyprop SITE off` line and is exact without one.
* A `__try` body in the original with no store of -2 to `[ebp-4]` and no `jmp` before the filter: the end of the body is
  never reached. `__assume(0);` as its last statement gives that (`0x10224460`, `0x10224640`).
* A method that loads `this` (`mov ecx, [ebp+8]`) before `and [ebp-4], 0` finds its owner before the `__try`: put
  `Owner *self = owner<Owner>(this);` in front of it, not inside. That was the last difference but block order in 19
  methods of `utccom.obj`, for instance `CAuxSym` (`0x1018a4a0`) and `StorageClass` (`0x10187cf0`). The filter and
  handler of these stand in the cold area: force their blocks after the `/`, the filter's lone `ret` included.

* For a `bool` result, `return (a || b) && c;` gave `xor eax, eax / inc eax` for true in
  `VECT_CgMdUseSetIntrinsic` (`0x10174fe0`). Writing `if ((a || b) && c) return true; return false;`
  gave `mov al, 1` and `xor al, al`. Only block order then differed.

* A recursive call at the end becomes a jump to just after the prologue. When a loop in the original reads its state
  again through the pointer at the top, try recursion before a `while`. But a short `jmp` back to the very first instruction of a
  function with no prologue (`eb xx` to the entry) is a `while`: there the call at the end compiles to a 5-byte `jmp`
  to the function's own name, with a relocation, which no block order shortens (`LurDeriveBlock`, 0x101d20f0).
* Load a member into a local when the original reads it once and compares it twice (`NColUsesInWindow`).
* `for (t = t->next; t; t = t->next)` for lists: the test goes to the bottom in functions that never ran, to the top
  in profiled ones. The second is block placement: `LAYOUT`, not a mistake.

* Two lists scanned one after the other with a pass counter: `for (;;) { while (leaf) { ... break; } if (pass++)
  break; leaf = t->src; }` gives the original's `xor ecx,ecx / mov eax,ecx / inc ecx / test eax,eax`; `for (pass = 0;
  pass < 2; ...)` gives `push 2` or a `cmp` (`ItfChangeToRealIndex`).
* A `for` loop whose entry jumps to the load of the next pointer is `for (; p; p = p->next)` with no step before it;
  advancing first moves the jump target (`LurUnrollNests`).
* A two-stage test inside a table scan written as nested ifs (`if (kind == K) { if (p == x) return i; }`), not `&&`,
  puts the second compare in a block of its own and keeps the loads in the original's order (`ItfCSEGetDataAddrVal`,
  `GetCopy`).
* Two copies of a search loop with the null test at the top and no outer `if (p)` keep the original's redundant
  `test esi, esi` (`GrgSetLineNum`).
* A sentinel set before the call that precedes a loop (`last = -1;`) schedules `or reg, -1` before the call
  (`GrgFindNearestDominator`).
* `return x < y ? A : B` into an out-parameter, with the table pointer read into a local after both bounds checks,
  turned a register difference into block order only (`ItfPasInterferenceOffset`).

* The last node of a list found with `lea edx, [eax] / mov eax, [eax] / test eax, eax / jne`: walk with a pointer to
  the link, `do { link = &n->next; n = *link; } while (n); *link = ...;`. `while (n->next) n = n->next;` gives
  `cmp dword ptr [edx], 0` (`LgoEvaluateZero`).
* Loops over the 64-bit words of a bit vector, at `/O2`: a zero fill `for (n = words; n; --n) *p++ = 0;` on
  `unsigned __int64 *` becomes `test ecx, ecx / je`, two dword stores of 0 and `rep movsd` from the vector onto
  itself 8 bytes on; a copy or an OR written `do { *d++ = *s++; } while (--n);` has no test in front, the AND-NOT
  written as a `for` has one (`LgoEvaluateZero`).
* A range test in a profiled function whose hot path does `cmp x, 0x7f / jbe` first and has `cmp x, 0x70` in the cold
  area is `x >= 0x70 && x <= 0x7f` in the source: the cold piece's copies of the same test have the source order.

* **Two branches that end in one shared epilogue in the original** (`jmp` to a single `pop ebp / ret 8`) where ours
  copies the epilogue into the branch: c2's code motion copies tails of 20 bytes or less. Not a source difference:
  force `codemotion FUNC Ln off` for the copied block (SetAddrOf, CalcOffset in p2dpc).

* A block that the profile kept after the return holds other code than the same block in line: `result = 1` is
  `xor esi, esi / inc esi` there and `inc esi` alone here (`NColAddingLoopBodyToCluster`, 0x1018a120). So the check
  does not call the function a layout one and `prove_layout.py` will not start on it. Give it the order instead,
  `--force 'layout:0,1,3,2' --record`: the forced build is byte-exact and that is what the marker says.

* A kind test that the original does as `shl eax, cl / and eax, 6 / je` and ours as `test al, 6`: the compiler turns the
  `and` into a `test` when the mask is all the expression gives. An inline helper that keeps the mask in a local and
  returns it by value keeps the `and` (`int mask = (1 << kind) & 6; if (!mask) return 0; return mask;`); a helper with a
  single `return`, or the expression in place, does not. `Tuple::CmpInstrsRename` (0x101e73a0, where this was found),
  `OptRenameTmpRegs` (0x101aecf0), `Tuple::AppendMemRefReg` (0x10141b20, both masks), `Tuple::UnlinkDst` (0x100b8ab0) and
  `Tuple::UnlinkSrc` (0x100b8590; in both the leaf test only, their memref test is a `test` in the original and stays
  one). Measured: in c2.dll 540 such tests after a `shl` keep the `and` and 376 are a `test`, with the same instructions
  around them, so read the original for each test. The helper does one more thing: a function that had no frame gets the
  `ebp` frame with one unused word that such originals often have (`push ebp / mov ebp, esp / push ecx`, `leave`), the
  mask being a variable now. `SduTreeRoot` (0x10061010) and `LoMdHasDstInPos` (0x1019cbe0) had no frame before it. So
  when an original has that frame and a kind test with an `and`, write the test this way first.

* Two kind masks where the original shifts twice from one seed (`mov eax, edx / shl eax, cl / and eax, 0xffe`, then
  `shl edx, cl / test dl, 0x60`) and ours shifts once (`shl edx, cl / mov eax, edx`): the source is right; every shape
  of the two tests merges the shifts, and forcing proves that the merge is one CSE decision. `--force 'flowlog:'` lists
  the `cse` sites; turn them off one at a time until the build is a layout one (`cse L5#6 off; cse L5#5 off` in
  `Tuple::InsertAfterLeaf`, 0x1004cd20; `cse L12#4 off; cse L12#5 off` in `Tuple::UnlinkDst`, 0x100b8ab0, and
  `Tuple::UnlinkSrc`, 0x100b8590): the first gives the second shift, the second the seed's register.

* `while (list) { ...; list = list->next; }`: step by reloading (`list = list->next`), not through the local that the
  body tested (`next = list->next; ...; list = next`). With the local the compiler knows the new `list` is not null
  and drops the test at the loop bottom (a `jmp` back); the original keeps `test / jne` there
  (`Tuple::GetListTailBeforeAuxiliaries`, 0x10178980; `HshMarkFreeSyms`, 0x101852b0).

* A loop that keeps its test at the top and ends in a `jmp` back to it, or that is entered by a jump over its step,
  where this build copies the test in front of the loop and ends in a conditional jump: no spelling of the loop is
  needed. With a profile c2 copies the test only when the instrumented build had it so. Force it with
  `counts:entry=1000 bi@ID.0=0:0:0 fill`, one `bi@` for each such loop; `--force countslog:` lists the IDs (`loop test
  L5 @1` is ID 1). A profile also makes c2 choose for speed, so a function with `push 8 / pop edx` or `leave` needs
  `speed:off` too. 0x101a65e0 and 0x10199010 are byte-exact with
  those two lines alone, 0x1009e8f0 and 0x1009b2f0 with them and the block order.
  Values the build moves out of the copied loop (a constant, a masked field) go back into it with the same line
  (`MdmAdjustRegParams`, 0x1015d430). When the loop sits inside an inlined helper, put `bi@ID.0=0:0:0` on that
  helper's own `counts` line (using a `docs/forced/` lines file when helper counts do not fit the marker); leaving a
  loop unrotated can also let `NColAttemptToSinkStore` sink a spill store behind the loop (`FgCodeMotion`, 0x10048d90:
  `counts ?SkipLabels@@YIPAVTuple@@PAV1@@Z entry=1000 fill bi@5.0=0:0:0`). Written in place, the helper's loops take
  `bi@` in the caller's line (`RdrOpName`, 0x100a7dd0: `bi@169.0=0:0:0 bi@173.0=0:0:0`).

* The same compare twice in a row (`cmp al, 2 / je A / cmp al, 2 / je B`) in a profiled function, where this build has it
  once: write the test that comes after them in the original between the two (`kind == 2 || kind == 6 && kind == 2`, not
  `kind == 2 && kind == 6`). `FgCompareMerge` folds only neighbours, and `PogoOptPeeps`, which runs after it and only with
  a profile, moves the test that is taken more often to the front, which brings the equal ones together. Force it with
  `counts` (and `speed:off` for a function made for size). Proven in `CleanSsaMdUpdateSets` (0x100675b0), at two places;
  written as two `if`s it matches, as one `||` expression no profile tried did it. Suspected only: other pairs in c2.dll,
  such as the one in `NColSubtractRangesFromTupRegions` (0x100c8860), which also needs its counts, come from the same step.

* A second test that the original keeps although an earlier branch already decided it in a profiled function (not a
  missing barrier): `GoptConstantFoldCompareBlk` (0x101119f0) skips folding a branch whose profile record has status 2
  or higher. Proven by forcing in `getsym` (0x10123ee0, `docs/forced/10123ee0.txt`): `status@361=2` in `getsym`'s
  `counts` line keeps the second `LINK_AUTO` linkage test, and `bi@1.0=0:0:1 bi@1.1=0:2` in `ChangeAlignment`'s
  `counts` line (status 2 on the rotated search loop's guard) keeps the null test after the symbol map search. Dead
  status stops only `GoptConstantFoldCompareBlk`, not `FgCompareMerge` (seen in `MscHandleBlockIntrinsic`, 0x1016dba0,
  where a guessed `_ReadWriteBarrier()` stopped the merge instead).

* One case's test in front of a switch's jump table (or a `cmp lo / jl / sub lo` guard ahead of it) is c2's own
  profile-guided peeling, not a hand-written `if` before the `switch`: force `vflags@N=2` with an ascending value
  histogram `v@N=KEY:COUNT,...` in `counts`. Keys are `2 * place` (1-based in ascending case order); odd keys count
  the gap after a case, with `1` for values below the first case. Out-of-order keys are dropped or misread
  (`ModPutL2Ssr`, 0x10120c40; `ModFindL2Ssr`, 0x10121000), and a key for a value that is not a case drops the whole
  profile (`RdrExtract`, 0x10148a80); `switch@L` keys are instead offset by subtracting the first case (`getsym`,
  0x10123ee0; `immed`, 0x100c36d0). Proven with `vflags@N=2`: `SymAlloc` (0x100a8c60, kind 3), `FgBuildBasicBlocks`
  (0x10108e80, both switches), `RdrExtract` (0x10148a80, kind 3), `RdrOpName` (0x100a7dd0, kind 1), `ModPutL2Ssr`
  (0x10120c40, kind 9 in `ModDontMergeSymbol`), `Tuple::CmpLeafs` (0x100a2480), `Tuple::Copy` (0x100dacf0),
  `Tuple::Alloc` (0x100db060) and `WrnInsertWarnPragmas` (0x100977a0). Use `vflags@N=0` when several hot cases or a
  range test are peeled in front of the table (`TypeSystem::Merger::MergeRecord`, 0x10131160: `vflags@1=0` peels four
  leaf kinds and `vflags@2=0` peels the range test).

* A switch with no range check before its jump table (and often an empty dword immediately ahead of its byte index
  table that can look like extra cases at the start) has `default: __assume(0);`. Removing it broke the match or
  added range checks in `SymAlloc` (0x100a8c60: kinds 0 to 2 were the empty default dword, not cases),
  `FgBuildBasicBlocks` (0x10108e80: `StaysWithBlock`), `RdrOpName` (0x100a7dd0), `QuesTrySetCCPattern` (0x10045940:
  `default: return 0` gave 473/360 differing walk lines) and `TypeSystem::Merger::MergeRecord` (0x10131160: 207).

* One field compared with two constants, each time in memory (`cmp dword ptr [ecx+8], 0x50d / jne`, later
  `cmp dword ptr [ecx+8], 0x524`): two `if` statements. Written `if (f == 0x50d || f == 0x524)` the field is loaded
  into a register once and compared twice from there (`MscDestructorForSym`, 0x10193300). `PogoInlineBadRmdrBlock`
  (0x1020f770) and `Tuple::FindAnAdjacentLabel` (0x101e7490) are exact with this shape.

* A list search whose result is tested for null once more after a hit, but not at the end of the list: an inline helper
  that returns the node from inside its loop (`while (p) { if (...) return p; p = p->prev; } return p;`), with the
  caller testing the result. `LoFinalCleanupFunclet` (0x10193c70), `GoptIsSymAvail` (0x10156d20),
  `LoptIsInductionVariableSym` (0x1010ff40).
* `lea r, [p+2]`, a loop that loads a word and adds 2, then `sub` and `sar 1`: `wcslen` with `#pragma intrinsic(wcslen)`,
  not a loop in the source (`dbprintw`, 0x101c0710; `dboutputToBuffer`, 0x101c04d0).
* `push 8 / pop ecx / cdq / idiv ecx` for `x % 8`, where ours uses `and`: keep the 8 in a variable and force `copyprop`
  off at its site (`LiIndent`, 0x101cea50; `LiSetColumn`, 0x101d0570).

## Names and types

The check compares mangled names, so a callee declared with other types is a different function.

* Declare every callee with the types of its public name (`check.py` prints the expected one): `tagSYM *`, not
  `void *`; `tagSYMLIST *`, `tagSYMBOL *`; `unsigned` against `int`. A function that takes nothing (`?...@@YIXXZ`)
  needs `()`, or the caller loads `ecx` and `edx` for it (`LurUnrollNests`).
* In a mangled name the back-references count the function's own name as 0, so `PAU1@` can be the second named
  type; `undname.exe` reads it out.
* `Tuple`'s static members (`FindNext`, `CmpLeafs`, `ReplaceSrc`, `RemoveSrc`, `MakeDataAddr`) only get the public name
  when declared inside `class Tuple`. The headers in `src/include/fleet/` each declare some of them; a file can also
  declare its own `class Tuple` with what it needs (`sched/atoms.cpp`). `Tuple::src` is at +0x30, `dst` at +0x34.
* A `TupleType` passed by value that the original builds with `push ecx / mov eax, esp / mov [eax], esi` needs the
  copy-constructing `TupleType` of `src/include/tuple.h` (`CreateRestrictUserVarDef`, `WvmMakeIndirLoadStore`,
  `CapChangeSDSUtoSDMU`).
* `Tuple::CmpLeafs` returns 0 when the leaves are equal: `if (!Tuple::CmpLeafs(a, b))`.
* One value in the wrong register, and the source changes it once and uses it on: whether the changed value has a name
  of its own decides that, in either direction. `int length = size + 1;` and not `size++`
  (`GenerateEntryPointAnnotation`, 0x1023ec10; `GenerateIsAliasedShaderAnnotation`, 0x1023ed90);
  `length = strlen(name); ++length;` and not `length = strlen(name) + 1` (`db_regsym`, 0x101beeb0; `db_attrSlotSym`,
  0x101becc0). All four are exact with it and had needed a `prio` or `reg` line.
* A pointer in ecx or edx although eax or ecx is free there (one `reg` line cures it), next to a compare of one of its
  fields in memory (`cmp byte ptr [ecx+0xc], 0x1a`): the field had a register of its own when c2 gave them out, and was
  folded into the compare afterwards. Read it into a local with an assertion on the value, in place or in an accessor:
  `unsigned char kind = t->kind; __assume(kind != 0); return kind;`. An assertion on the pointer, or a reference to the
  field, does not do it. `PogoFgDisengageProbabilityMode` (0x1020af50), `PogoFgInitIgnoredArcs` (0x1020d3d0),
  `PogoFgSplitBlock` (0x1020ec70) and `FindProperDefSymBBLimited` (0x101e7540) are exact with it.
* `mov ecx, [eax+n] / call` where ours has `mov ecx, [ecx+n] / call`: the pointer is tied to the register of the argument
  that is loaded through it. A local for the argument with an assertion unties it, `Tuple *list = p->held->list;
  __assume(list != 0); Tuple::FreeList(list);`; the local alone does not. `RdrFreePostList` (0x101e1f10),
  `RdrFreePreList` (0x101e1f50) and `PogoFgFixJccToJcc` (0x1020b300) are exact with it. That the original had such
  assertions is not known.

## Reading fields

* `(unsigned short)t->type & 0xfff` gives `movzx eax, word ptr [..+0x10]` then `and`; compared with a constant it gives
  `mov ax, [..] / mov ecx, 0xfff / and ax, cx` (`ItfInterferenceOffset`, `LoptRewriteAddAsLEA`).
* A table of 16-byte entries indexed as 8-byte words with the index doubled separately (`slot += slot`) gives
  `add ecx, ecx` and `[base + ecx*8 + N]`; a 16-byte struct gives `shl 4` (`ItfPasInterferenceOffset`).
* Base and index the wrong way round in a read of `[reg+reg]` (`swap N` cures it), with an offset that comes from a
  call: advance the pointer and read through it, `data += Skip(data, size); ... *data`, not `data[Skip(data, size)]`
  (`IMetaIsByRefOrPinned`, 0x101f16c0; `IMetaIsPtrOrByRef`, 0x100eefb0). Writing the sum the other way round changes
  nothing.
* A thread-local table: name the `__declspec(thread)` variable in every address (`(char *)tls_ec28 + i * 0x18 + 8`).
  A local copy of the table pointer swaps base and index in the SIB byte (`GetCopy`).
* An unaligned dword member (+0x4d) is read through a `#pragma pack(1)` struct.
* A 64-bit member passed by value: read it as one `__int64` (`push [x+0x2c] / push [x+0x28]`); built from two halves
  it gives `cdq / xor / or`.

* A bit vector made with `movzx esi, byte ptr [eax+4] / or esi, 0x4000 / mov [eax+4], esi`, and later
  `mov byte ptr [eax+4], 9`: the second word is two bit-fields, `int pool : 8; unsigned size : 24;`. `size = 0x40`
  gives the `movzx / or`, `pool = 9` the byte store, `tls_5c8[bv->pool]` the `movsx` in the free
  (`LgoEvaluateZero`).
* The same field compared several times in memory (`cmp dword ptr [eax+0x20], 0x70`, then `0x7f`, `0x90`, `0x15f`), or a
  whole chain such as `t->src->next->sym` loaded again for every test, where ours loads it once: read the fields through
  small accessors with an `__assume`, `static __forceinline tagSYM *SymOf(Tuple *t) { __assume(t != 0); return t->sym; }`,
  and call the accessor at every use. An assertion that becomes `__assume` in a release build has this form; that c2's
  own source had such accessors is only inferred.
  - With it `LgoMakeFullRegMov` (0x101a7da0) went from 85% to a forced match, and `LgoEvaluateZero` (0x1006d150) from 87%
    to 91%: its 46 tests for an XMM register have the original's compares, at `/O1` and `/O2`, with no line forced for
    them.
  - Why: `GoptSingleUseCopyProp` folds the inlined accessors' results into their uses, after which equal reads are
    merged. An `__assume` makes it keep the results before it, so the reads hang on different variables and stay apart
    (c2scope, `docs/c2/loadcse.md` section 9: changing the opcode it tests for merged them again).
  - One assertion can do it for a whole function. The `__assume` does not have to be in the accessor: it is enough that
    it stands somewhere behind the read on a way forward (`src/globopt/singleusecopyprop.cpp`). So when the original
    repeats its reads in the loops, but folds the same reads behind them, write plain accessors and one `__assume`
    after the last loop. `OptLeftWeightTree` (0x100abf60) and `FactCanonSort` (0x100ac2c0) are proven this way; both
    have one inline helper in a loop and again at the end, with other code in each place. Without the assertion neither
    is; in `FactCanonSort` it does nothing in front of the loops, and in every accessor it keeps the reads at the end
    apart too. What it says does not matter: `__assume(1)` gives the same code in both.
    `SwJumpTableSplit` (0x101674f0) needs one as well, in an accessor that it calls once, behind its loops.
  - `src/include/accessors.h` writes them: `CHECKED_READ(sym)` defines `Read_sym(p)`. The accessor has to return the field;
    an inline function that only checks the pointer and returns it changes nothing. Tried on 1,200 open functions (every
    field a function reads, one at a time, then together), it brought 200 closer, 122 of them by 2 points or more.
  - `volatile` gives the reads too, but in `LgoEvaluateZero`'s hot blocks the profile has put the `<= 0x7f` test before
    the `>= 0x70` one, which a compiler may not do with volatile reads.
  - A `volatile` read also costs stack: with one in the function, the locals whose address is taken no longer share
    slots, the frame is larger than the original's, and `cjoin` on them is refused (`LiveOnDef`). So a note that says
    this of a body with a volatile read has the source to change first. Measured in
    `DD_HoistStructAccessesInAddressExpressions` (0x10160360): the frame is 16 bytes larger with one volatile read
    than with `_ReadWriteBarrier()` at the start of both arms, which gives the same second load. In `OptBitfieldStores`
    (0x10170680) the temporary whose address goes to a call shared its slot only when two volatile reads became plain
    reads with `cse SITE off`. Both are proven with those sources. That the volatile read counts as a use of every
    such local is a guess from this, not traced.
  - `_ReadWriteBarrier()` gives the reads as well, but it also stops c2 from doing what the original did around it.
    When a body has one and a test, a load or a store near it stands in the wrong place, take it out first, and keep
    the reads apart with the accessors above or with `cse SITE off`. In `VECT_VectorizeMemoryAccess` (0x10175100) it
    kept c2 from jumping past a test whose answer it knew, and from lifting a load that both sides of a branch begin
    with to the front of the branch (the sign of that one: a reload one block too early in one arm only). In
    `RefCountingOpt::RemoveRedundent` (0x1008e210) a spilled value was stored before the load instead of after it. In
    `SubstituteReturnExpr` (0x10191ac0), where it kept two cases of a `switch` apart, it left an empty block with a
    jump of its own; an `__assume` on the pointer keeps them apart without one. All three are proven without a
    barrier.
  - Where c2 still shares two equal reads (a `cse SITE off` line cures it), read through a reference beside the
    assertion:
    `static __forceinline long OffsetOf(tagSYM *sym) { auto &offset = sym->offset; __assume(&offset != 0); return offset; }`.
    It takes both, the reference and an `__assume`, in the same inline function. `LurDeriveInitial` (0x101d2100),
    `CgiWriteDR` (0x1024fdd0), `WvmEhSetDtorFlag` (0x101f9800) and `GoptFoldConstantWcslen` (0x101c34e0, where
    `CHECKED_READ` changes nothing) are exact with it and no line. In `GoptRevertMinMaxOpquestion` (0x1018eb30) the
    second read comes out as the original's copy of the register. It does not keep a shared *address* apart: for a
    member of the thread's state, take the reference to the whole state (`und_namew`, 0x100fa9c0).
* A `__forceinline` helper that reads a field or value into a named local and returns it (or masks it) can keep each
  use's copy or mask apart instead of folding them together, even without an `__assume` inside the helper:
  `RefCounting::TryCreateRefInstrFromCall` (0x100ba400: `unsigned bits = sym->field_50; return bits & 0x7f;`, mask
  applied anew at each compare; an assertion in `HelperKind` was not needed) and `CgiUMul128` (0x1024f2a0:
  `unsigned short size = type.Size(); return size;`, three separate registers; why the 16-bit widening stays apart is
  suspected, not traced). Do not rely on the local alone: `SymbolEmission::CompareSymOrderInternal` (0x1011c720:
  `unsigned kind = s->kind; return kind;`) keeps its locals apart only with a later `__assume(ownerA != 0)` (moving
  the assertion into `KindOf` folds later locals), and `CgiBitScan` (0x10249400) needs both the 16-bit local and
  `__assume(size <= 0xfff)` inside `Size`.
* `mov ecx, 0x360`, then `[eax+ecx+3]` and `[eax+ecx+4]`, where ours has `[eax+0x363]` and `[eax+0x364]`: two members of an
  inner struct share the inner struct's offset. The accessor has to put the inner struct's address in a local of its own,
  `Features *features = &module->features; return features;`; with `return &module->features;` c2 adds the offsets up.
  Measured with and without the local in `VECT_IsaRuntimeChecks` (0x101b1280), `CgiRequireScalarStoresForPacking`
  (0x101b40e0) and `CgiInsertInstrAvailableForPacking` (0x101b3760).
* `mov al, [m] / test al, al` where ours has `cmp byte ptr [m], 0`, or a `movzx` of its own before a shift or a test: an
  `__assume` between the read and its use keeps c2 from folding them. In an accessor, `unsigned char mark = x->mark;
  __assume(x != 0); return mark;` (0x100ed270); on the value itself, `unsigned bits = byte; __assume(bits < 256);`
  (0x100fc8a0).

* A bit-field that the original shifts out and masks before the test (`shr eax, 7 / and eax, 1 / cmp`), where ours folds
  it into one `test`: an inline accessor with the assertion **after** the read, `unsigned v = s->bit; __assume(s != 0);
  return v;`. `CHECKED_READ` asserts before the read and does not do it. `WvmGetUnsupportedNativeFromMSIL` (0x101f7790),
  `WvmAttachTypeSigSym` (0x101f62c0), `PogoInlinePruneArcsFromShape` (0x10211050, a comparison).
* The store of a bit-field that the original does with the bit extracted first (`shr / and 1`, then the `xor` merge into a
  copy of the old byte), where ours folds the mask into the merge: an inline setter with an assertion before the store,
  `__assume(v <= 1); field = v;` or one on the pointer. `InvertCBranchCondCode` (0x10048330), `ReverseCBranch`
  (0x101863a0), `RgnTranslateExcept` (0x101b4210), `RgnTranslateFilter` (0x101b4260).
* `mov word ptr [x], imm16` can be two stores of a byte each: they are joined into one with an immediate, where one
  16-bit store goes through a register (`WvmCastArgumentFromVoidPtr`, 0x101f6870; `WvmCastArgumentToVoidPtr`, 0x101f6900).
* The original loads a value from memory into one register, uses it there (a test, a push), and copies it to a second
  register for a later use, where yours keeps the one register: the original has two values there, not one value in two
  places. A second variable on the same read does not give that, since c2 merges a copy whenever neither side changes
  while the other lives. Write the read out again at the later use (`op->src->next` a second time), then force the
  sharing of that second read off: `cse L7#5 off` (`flowlog:` prints the sites). An address made of two loads needs both
  sites off, and either one alone changes nothing. When `ncollog:` says that the first value was folded (computed again
  at its uses), add `recalc VAR off`. Proven by forcing in `opeq_tryToCreateOpeq` (0x1019b5d0, two sites),
  `LoSpecialDivRem` (0x1014d4a0, one site and two `recalc`) and `GoptCanonicalize` (0x10110030,
  `docs/forced/10110030.txt`). With one read in the source there is no site to switch off, so a sweep of `cse` lines on
  such a source shows nothing. Seen once without a `cse` line: the first value has a later use across a call that c2
  knows writes no memory, because the callee's body stands in the file (`PtInlProcessRmdrBlockForBenefit`, 0x10180760).

## The frame

* A 4-byte local that nothing uses (`push ecx` first and `pop ecx` last, or a frame 4 bytes larger) is padding: the
  compiler keeps the stack aligned to 8. It is there when the function's own stack arguments, the return address, the
  saved registers and the locals do not add up to a multiple of 8 without it. `AppendSdsuDst` (0x10181380) saves two
  registers and has it; `CgiReadBarrier` (0x1024dfa0) makes the same `AppendDst` call, saves three and has not. Of 721
  functions with such a local, 623 fit the sum; the other 98 were not looked at (a spill that was removed later leaves
  one too: `RgnMakeRegion`). `and esp, -8` at the start (477 functions) is the other form of the same alignment.
  When `frame align pad` is refused or does not fit (the function makes no call, or saves a register late, which c2
  never does in a function that it keeps aligned), the word can be the slot of a spilled temporary: c2 gives the value
  a slot, then keeps it in its register, because it lives in one block only. Try `spill tNNN` for each temporary in
  turn (`reg:*=esi` lists them). If the slots then stand in the wrong order, `corder` takes the temporary by its
  number: `spill t345; corder _sym < @1` in `NColMdAddToPreferences` (0x10069010), `spill t238` in `crack_cmd`
  (0x100f9730).
  A function that keeps the stack aligned need not have the extra word: when its frame is a multiple of 8 already, only
  the place of the first instructions shows it. So before you force an `order` line at the start of a function, try
  `frame:align=pad` alone. It adds no byte to 0x101b23a0, 0x1016dab0, 0x10226920 (three allocators) and 0x10158e20 and
  is all they need; each had been forced with an `order` line.

  No source of the function itself gives it. The whole-program link decides it (`CgFinalDoubleAlignDecision` of the x86
  compiler, read by c2scope): a function is kept aligned when all its callers already are, and padded when it has 8-byte
  data or calls a function that counts on the alignment. Measured: under `// build: ltcg`, `AppendSdsuDst` between a
  callee and a caller with loops over `double` comes out byte-exact with its padding. Don't add such neighbours to a file
  to get it: they are not in the original. Force the padding instead.

  c2force forces both forms: `frame:align=pad` (c2scope 4d5054d or later) and `frame:align=on`. Of 366 open functions with
  such a local, 117 are byte-exact with `pad` alone and 18 more with the block order forced too
  (`prove_layout.py ADDRESS --with frame:align=pad`). `frame align pad` counts for a
  `forced` marker, and so does `frame align on` (AGENTS.md, *The unused stack slot*; `docs/acceptance.md`).

  The padding also decides where registers are saved. This compiler delays `push esi` past an early exit that doesn't
  need it, and ends that exit with a `ret` of its own, but never in a function whose stack it keeps aligned
  (`MdmCanShrinkWrap` of the x86 compiler, traced by c2scope). So when the original saves everything in its prologue and
  this build doesn't, look for the `push ecx` and force the padding: that alone makes `CDbgInfoGenerator::MergeSymList`
  (0x101dcd70), both `RunAfterBottomUpPass` (0x10136930, 0x1013a890), `RgnAddErrorTargets` (0x101a2e70) and
  `ItfAddBvToPasBvPairs` (0x101cc7d0) byte-exact, and with the block order `OutputToStdErr` (0x101942a0),
  `NColRemovePlaceholders` (0x1018a510) and `FactUseCounts` (0x10189a50). Open: some originals save everything in the
  prologue and have no padding (`GdfRemoveArtificialAssigns`, 0x1009c020).
* In `ThrownExceptionSolver::FinalizeNode` (`0x10138780`), aligning the local `CollectDeadCatchesVisitor`
  to eight bytes produced `and esp, -8` and esp-relative accesses instead of `[ebp - 8]` and `[ebp - 4]`.
  The ordinary `ltcg /Ob1` build then matched.
* In both propagation methods (`0x10138260`, `0x10137be0`), clearing the embedded visitor's flags directly
  used solver-relative addresses. Moving the stores into inline `Reset` methods made the compiler reuse
  the visitor pointer passed to `PostOrderTraversal` for the stores. Only block order then differed.

* Two locals stand in each other's stack slot and little else differs: move their uses before you force `corder`. c2
  sorts the slots by the number of uses, and among locals with the same number the one that reaches its last use first
  in the code comes first. The order of the declarations does not matter. So exchange two statements, or two cases of a
  large `switch`. `Encode` (0x100c0a30): the case for an entry has to stand in front of the one for a segment change;
  the other way round, `home` and `otherEnd` have each other's slot. `DD_Trapezoidal_Banerjee` (0x100ec300):
  `a->coefficients` is read before `countA = 0`; read behind it, two integers and two arrays change places. Both are
  built with `/GS`.
  Measured with `/O1` on a small function that passes the addresses of two or three `int` locals to calls: the most
  used one is nearest to `ebp` (with `/GS`, nearest to the buffer below the cookie). Of two with equal use, the one that
  is finished first is the nearer one with `/GS-` and the farther one with `/GS`. A small `switch` did not react to the
  order of its cases, because c2 orders the tests itself. How a profile weighs the uses was not measured.
* Two `push ecx` where one local is used: `int slots[2]; int &count = slots[1];` and pass `&count` (`GetUserVars`).
* `push ebp / mov ebp, esp / and esp, 0xfffffff8` with the locals addressed from `esp`: the double-aligned frame
  (475 functions of the DLL have it). The compiler only ever makes it when frame pointers may be omitted, so it needs
  `// build: /Oy`; with the default `/Oy-` no source gives it. What decides it is c2's double-alignment pass, which
  counts 8-byte floating values on the stack by loop depth: two `double` locals whose addresses are passed to calls
  inside a loop give the frame at `/O2 /Oy`. `__int64` locals and 64-bit members do not count on this compiler (a
  12-byte `{ node; unsigned __int64 bits; }` iterator in a loop: no alignment). A function without doubles that
  has the frame (`LgoEvaluateZero` 0x1006d150, `Tuple::Remove`, `p2malloc`) did not get it from its own code. The 2005
  compiler's version of the pass also takes a per-function value from the profile and weights from the call graph of
  the whole link; that is the likely source here, and a build of one file does not reproduce it (not shown: a callee
  with doubles, called from one place in a loop, did not align its caller in a one-file `ltcg` build).
* The same `and esp, -8` frame from a local declared 8-byte aligned (`__declspec(align(8))`), with the locals then
  addressed from `esp` instead of `[ebp - N]`: the local `CollectDeadCatchesVisitor` in
  `ThrownExceptionSolver::FinalizeNode` (`0x10138780`, `ltcg /Ob1`) and the 16-byte relocation record in
  `GenerateReloc` (`0x10119b10`, `/Oy`: `and esp, -8; sub esp, 0x14`, the record at `[esp + 4]`). With `/Oy-` the
  same local saves the stack pointer in `ebx` instead (`GenerateReloc`).
* `sub esp, 0xc`: an out-parameter that is the second field of an 8-byte local struct
  (`ItfAddRestrictUserVarDerefSideEffectBarrier`).
* The original stores a value to its stack slot and never reads it there, and ours leaves the store out. c2 keeps it
  when the variable's address goes to a function, also from a branch that it folds away later: an inline helper that
  takes the variable by reference or by pointer and has `if (op == 0 && Check(variable)) return 0;`, called with a
  constant `op` that is not 0. No code is left of the test or the call. A store through a `volatile` pointer keeps it
  too, but makes the frame larger. `LmdBeginHandleEntry` (0x100bfa00, a type) and `std::_Tree::_Insert_hint`
  (0x100960e0, the null of an iterator's default constructor) are proven this way. What the original's own check was
  is not known.

## Inlining and tail calls

* The checksum checks in `coffemit.obj` have two different endings. At `0x100f6920` declaring
  `assert` as `__declspec(noreturn)` gave `call assert; int3`. With a plain declaration and
  `__assume(0)` after the call it became `jmp assert`, as needed at `0x1011b530` and `0x1011d7f0`.
  The two declarations are in separate translation units.
* In `CoffCopySymName` (`0x100f7190`) `/Oi` with `#pragma function(memcpy)` still gave a direct call
  to `memcpy`. Enabling just `#pragma intrinsic(strlen)` and declaring `memcpy` with `dllimport`
  before the CRT headers gave the indirect import call while retaining the inline length scan in
  `CoffGetAuxSymCount` (`0x1018a4f0`).

* A `static inline` helper called twice is not inlined at `/O1`; `__forceinline` gives the original's reuse of one
  constant register (`SchmdAgiStall`).
* `jmp Callee` at the end: `if (...) return Callee(a, b);` as the first statement (`SchmdAgiStall`).
* A call that never returns (`_Xlen`, `_Xran`) stands in the middle of the original, with the branch jumping over it, where
  this build moves it behind the `ret` and turns the branch round: the source is right, and the original's profile kept
  the source order. Force that order in full (`layout:0,1,2,3,4`; `blocks:` gives the count). Proven in the `_Reserve` of
  two vectors (0x101dd450, 0x101d7ae0) and in string members (0x1023ace0, 0x101c0320), the last two with a dead argument.
* Calls through an import's slot each time (`call dword ptr [__imp_...]`), where ours keeps the slot's address in a
  register (`recalc tNNN on` cures it): the callee is a library member that is defined in its class, so the compiler saw
  a body. Give the imported member one, with `__declspec(noinline)`; an empty one does it too, tried in the first
  (`pbackfail` and `underflow` of `basic_stringbuf`, 0x1023b860, 0x1023b900, 0x1023c4e0, 0x1023c590).
* Two calls of `construct` in the original's `push_back` where this build shares one: `ftail:L7=off`, with the label that
  `flowlog:` prints with `call 1`. Proven in three vectors (0x10240de0, 0x101dd570, 0x10240d20). Both branches have to
  write the call the same way, with one `++_Mylast` after them.

## Thread-local state

* `mov eax, fs:[0x2c] / mov ecx, [__tls_index] / mov eax, [eax+ecx*4] / mov eax, [eax+0x1073c]` is one read of a
  `__declspec(thread)` variable, here `tls_1073c`.
* `mov eax, [eax+ecx*4] / add eax, 8 / mov eax, [eax+0x10734]` is the same variable (8 + 0x10734) reached through a
  pointer to the thread's state at offset 8. 469 functions have it, some only for one of their reads. Naming the variable,
  or a pointer that is used once, gives the folded `[eax+0x1073c]`: `GoptSingleUseCopyProp` forwards the pointer into its
  only use. It stays when something stops that:
  * `char *state = tls_8; __assume(state != 0); ... state->field` (`extern __declspec(thread) char tls_8[];`, or a struct
    of that name). Any `__assume` between the pointer and its use will do. `PogoGetCallCount`, `PogoSetBranchCount`,
    `PogoTupInvertCBranch` and `CgiReadBarrier` became exact with it, `MdmDebugCookieInfo` and
    `UWAttachPogoSeparatedCodeChain` forced matches; ten others came 2 to 9 points closer.
  * a second use of the pointer, a loop around its use, or a join between the two (`NColTerminateAvailability`);
  * a class argument with a copy constructor that is built before another argument (`MSILGenConst0` to `8`,
    `MSILReadU4`).

  Which of these the original had is not known; asserts that are `__assume` in a release build would explain all of them.
* In a `// build: ltcg` file the offsets of `extern __declspec(thread)` variables come from the file's own link: each
  name gets the next 16 bytes, in the order of the names, so `tls_ed24` is compared as `+0xf0` and fails. Declare one
  struct for the whole state instead, padded so that its members land on the original's offsets when the struct starts
  where the link puts it, and name it after that start: `struct ThreadState { char field_e0[0xdcbc - 0xe0]; int
  field_dcbc; ... }; extern __declspec(thread) ThreadState tls_e0;`. The start is the lowest offset `check.py` shows for
  the separate variables; it changes when the file calls more functions it does not define. Done in `LateGlobalOptimize`
  (0x1007bac0), `Tuple::ReplaceSrcMemOpt` (0x1004d0b0), `FgRemoveDeadCodeAfterBranchOrReturn` (0x100b4030) and
  `PogoOptTraceIsDead` (0x10216310): nothing else about the offsets was wrong. To keep the struct at offset 0 in a
  `// build: ltcg` file, **define** `__declspec(thread) ThreadState tls_0;` in the file rather than declaring it
  `extern` (`makeEA`, 0x100c2d20; `InlCollectBlockCmpInfo`, 0x10083ba0; `MscAvoidStoreForwardStalls`, 0x10179940;
  `RdrExtract`, 0x10148a80).

## Open

* After a loop `while (t) ...; return 0;` the original sets `eax` to 0 again although the loop just found it to be 0.
  This compiler leaves that out (`FindNextInstrSegment`, `NColHasComponents`, `FindPrevLabelOrInstr`; `/O2` keeps it).
  The first release of the compiler does the same, so it is not the version. Which source keeps it?
* Not reproduced: the original does not reload `ecx` between two fastcall calls on one pointer (`SbvFreeList`, then
  `BvFreePbv`, in `ColRemoveGlobregFromHashTable`), relying on whole-program knowledge that the first callee keeps
  `ecx`. An extern declaration under `// build: ltcg` did not do it.
* Not reproduced: a `kind == 3 || kind == 2` test whose second compare sits in a cold block (`cmp al, 2`) in
  `ItfManagedParseObjectField`; `||` gives it inline, `case 3: case 2:` gives `sub al, 2 / cmp al, 1 / ja`.
* The original merges two returns that this build keeps apart, and a replayed profile does the same:
  `PogoMdExceptProbeLoc` (0x1021d980) is byte-exact with c2force's `counts entry=1000 fill`, a line the project does not
  count yet.
