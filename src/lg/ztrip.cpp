// build: ltcg
// Loop rotation: the zero-trip test.

struct tagFUNC;
struct tagBLOCK;
struct tagARC;
struct tagSYMBOL;
struct tagGRAPHNODE;
struct tagGRAPHEDGE;
struct tagPOGOCALLSITE;
struct tagPROBEINFO;
struct tagPOGOBRANCHINFO;
enum POGOBRANCHTYPE { POGO_BRANCH_COND = 1 };
enum POGOBRANCHSTATUS { POGO_STATUS_NONE };

struct tagPROBEINFO {
    tagPOGOCALLSITE *site;          // 00
    char field_4[4];
    unsigned id;                    // 08
    char field_c[4];
    unsigned count;                 // 10
};

struct tagPOGOBRANCHINFO {
    char field_0[0x14];
    int field_14;                   // 14
};

class Tuple {
public:
    char field_0[4];
    Tuple *next;                    // 04
    unsigned opcode;                // 08
    unsigned char kind;             // 0c
    unsigned char flags;            // 0d
    char field_e[0x18 - 0xe];
    Tuple *prev;                    // 18
    char field_1c[0x24 - 0x1c];
    void *sym;                      // 24: an operand's symbol
    void *block;                    // 28: a label's block; a branch's probe
    char field_2c[4];
    Tuple *src;                     // 30
    char field_34[0x3c - 0x34];
    int field_3c;                   // 3c

    static Tuple *__fastcall MakeLabel(tagSYMBOL *sym);
    static void __fastcall InsertBefore(Tuple *at, Tuple *t);
    static void __fastcall InsertAfter(Tuple *at, Tuple *t);
    static void __fastcall InsertListAfter(Tuple *at, Tuple *list, Tuple *end);
    static void __fastcall Remove(Tuple *t, int keep);
    static Tuple *__fastcall FindNextInstr(Tuple *t);
    static Tuple *__fastcall CopyUniqueList(Tuple *list, Tuple **last);
    static void __fastcall ReplaceBranchTarget(Tuple *branch, Tuple *label, int keep);
    static void __fastcall InvertCBranch(Tuple *branch);
    void set_wasZeroTripTested(unsigned char on);
};

#pragma pack(push, 1)
struct LABELSYM {
    char field_0[0x37];
    Tuple *label;                   // 37
};
#pragma pack(pop)

// The symbol of a branch's flags operand: the tuple that set them.
struct FLAGSYM {
    char field_0[0x18];
    Tuple *def;                     // 18
};

struct tagLOOP;

struct tagBLOCK {
    tagBLOCK *next;                 // 00
    tagBLOCK *prev;                 // 04
    tagARC *preds;                  // 08
    tagARC *succs;                  // 0c
    char field_10[0x1c - 0x10];
    Tuple *first;                   // 1c
    Tuple *last;                    // 20
    char field_24[0xac - 0x24];
    tagLOOP *loop;                  // ac
};

struct tagARC {
    tagARC *nextSucc;               // 00
    tagARC *nextPred;               // 04
    tagBLOCK *src;                  // 08
    tagBLOCK *dst;                  // 0c
};

struct tagLOOP {
    char field_0[8];
    tagLOOP *parent;                // 08
    char field_c[0x14 - 0xc];
    tagBLOCK *head;                 // 14
    tagBLOCK *tail;                 // 18
    char field_1c[0x4c - 0x1c];
    unsigned flags;                 // 4c: 1 irreducible, 2 rotated
};

struct tagFUNC {
    char field_0[0xc];
    tagLOOP *loops;                 // 0c
};

enum {
    TK_BRANCH = 0x11,
    TK_PROBE = 0x14,
    TK_LABEL = 0x1a,
    OP_DONTROTATE = 0x583,
    OP_ZTRIPPROBE = 0x58f,
};

tagGRAPHEDGE *__fastcall GrFindEdge(tagGRAPHNODE *from, tagGRAPHNODE *to);
int __fastcall LgHasZtripTest(tagLOOP *loop, tagBLOCK *head);
int __fastcall LgUsefulZtripTest(tagFUNC *func, tagLOOP *loop, tagBLOCK *head, tagBLOCK *tail);
int __fastcall LgDontDupLoopTest(tagBLOCK *head);
int __fastcall LgIsLoopBody(tagLOOP *loop, tagBLOCK *b);
int __fastcall LgTransferDest(tagARC *a, Tuple *label, Tuple *oldLabel, tagFUNC *func);
void __fastcall LgUpdateTails(tagLOOP *loop, tagBLOCK *tail);
void __fastcall FgChangeSource(tagARC *a, tagBLOCK *src, tagFUNC *func);
void __fastcall FgChangeSink(tagARC *a, tagBLOCK *dst, tagFUNC *func);
Tuple *__fastcall FgMakeGoto(Tuple *label, Tuple *at);
tagBLOCK *__fastcall FgSplitBlock(tagFUNC *func, tagBLOCK *b, Tuple *at);
tagARC *__fastcall FgAddArc(tagFUNC *func, tagBLOCK *from, tagBLOCK *to);
tagSYMBOL *__fastcall newlabel();
void __fastcall ItfChangeToRealIndex(Tuple *t);
int __fastcall PogoPreProbeZeroTripTest(tagBLOCK *head);
void __fastcall PogoProbeZeroTripTest(tagFUNC *func, Tuple *branch, Tuple *copy);
tagPOGOBRANCHINFO *__fastcall PogoLookupBranchInfoFromData(tagPOGOCALLSITE *site, unsigned id, unsigned count,
                                                           POGOBRANCHTYPE type);
tagPOGOBRANCHINFO *__fastcall PogoLookupBranchInfo(tagPROBEINFO *probe);
POGOBRANCHSTATUS __fastcall PogoGetBranchStatus(tagPROBEINFO *probe);
int __fastcall PogoBranchStatusIsLive(POGOBRANCHSTATUS status);

struct ThreadState {
    char field_0[0xdcf4];
    int rotateLoops;                // dcf4: loops are to be rotated
    char field_dcf8[0x1073c - 0xdcf8];
    int profileMode;                // 1073c: 1 instrument, 2 optimise with a profile
};
__declspec(thread) ThreadState tls_0;

// The original compares the mode in memory at each test; the __assume on the address keeps the reads apart.
static __forceinline int ProfileMode()
{
    ThreadState *state = &tls_0;
    __assume(state != 0);
    return state->profileMode;
}

// Read through a function, the kind holds a register while c2 gives them out, and the tuple keeps its own.
static __forceinline unsigned char KindOf(Tuple *t)
{
    return t->kind;
}

static __forceinline int IsUncondBranch(Tuple *t)
{
    unsigned op;
    if (t->field_3c != 0)
        return 0;
    op = t->opcode;
    if (op == 0x54d)
        return 0;
    if (op <= 0x5bb)
        return 1;
    if (op >= 0x71d)
        return 1;
    return op == 0x627 || op == 0x63f || op == 0x6ae || op == 0x6af;
}

// The original finishes each of these loads before it computes the next address; the __assume keeps that order.
static __forceinline Tuple *NextOf(Tuple *t)
{
    Tuple *next = t->next;
    __assume(next != 0);
    return next;
}

// The original reads the next tuple of the tail's first one again at each use; the __assume on the address keeps that.
static __forceinline Tuple *ReadNext(Tuple *t)
{
    Tuple *&next = t->next;
    __assume(&next != 0);
    return next;
}

static __forceinline Tuple *PrevOf(Tuple *t)
{
    Tuple *prev = t->prev;
    __assume(prev != 0);
    return prev;
}

static __forceinline Tuple *BranchLabel(Tuple *branch)
{
    return ((LABELSYM *)branch->src->sym)->label;
}

// Its own body (src/lg/updatetails.cpp): the link sees that it keeps edx, so the caller does not load its block again.
__declspec(noinline) void __fastcall LgUpdateTails(tagLOOP *loop, tagBLOCK *tail)
{
    tagBLOCK *old = loop->tail;
    do {
        loop->tail = tail;
        loop = loop->parent;
    } while (loop && loop->tail == old);
}

void Free(Tuple *t);

// Its own body (src/tuple/list_edits.cpp): the link drops the argument that it does not read.
__declspec(noinline) void __fastcall Tuple::Remove(Tuple *t, int)
{
    t->prev->next = t->next;
    t->next->prev = t->prev;
    Free(t);
}

struct tagGRAPHEDGE {
    tagGRAPHEDGE *nextOut;          // 00
    tagGRAPHEDGE *nextIn;           // 04
    tagGRAPHNODE *source;           // 08
    tagGRAPHNODE *sink;             // 0c
};

struct tagGRAPHNODE {
    char field_0[0xc];
    tagGRAPHEDGE *outgoing;         // 0c
};

// Its own body (src/graph/links.cpp): the link sees that it keeps edx, so the caller does not load the loop's head again
// for LgHasZtripTest.
__declspec(noinline) tagGRAPHEDGE *__fastcall GrFindEdge(tagGRAPHNODE *source, tagGRAPHNODE *sink)
{
    for (tagGRAPHEDGE *edge = source->outgoing; edge; edge = edge->nextOut)
        if (edge->sink == sink)
            return edge;
    return 0;
}

// The loop's head ends in a conditional exit and its tail in a jump back to the head: copy the head's test below
// the tail (inverted, back to the head) and leave the original above the loop as the zero-trip guard. With
// instrumentation (profile flag 1) the test is only probed; with a profile (2) a branch whose recorded status is
// live keeps its place.
// @ 0x100496c0 forced 0,1,2,16,17,20,18,19~,21,22,23,24,25,26,32,33,46,47,48,50,52,64,66,67,68,69,70,71,72,75,76,82,83,84,85,86,87,88,91,92,95,97,99,101,34,100,93,94,77,78,79,80,81,73,74,3,49~,65,96,89/4,5,6,7,8,9,10,11,12,13,14,51,15,27,28,29,30,31,35,36,37,38,39,40,41,42,43,44,45,53,54,55,56,57,58,59,60,61,62,63,90,98; frame align pad
int __fastcall LgZtripTest1(tagLOOP *loop, tagFUNC *func)
{
    if (!loop)
        return 0;
    if (!tls_0.rotateLoops)
        return 0;
    tagBLOCK *head = loop->head;
    if (loop->flags & 1) {
        if (tls_0.profileMode == 2) {
            Tuple *jcc = head->last->prev;
            if (KindOf(jcc) == TK_BRANCH && !IsUncondBranch(jcc) && jcc->opcode != 0x54d)
                PogoProbeZeroTripTest(func, jcc, 0);
        }
        return 0;
    }
    if (head) {
        for (Tuple *t = NextOf(head->first); t != head->last; t = t->next)
            if ((t->flags & 1) && t->opcode == OP_DONTROTATE)
                return 0;
    }
    tagBLOCK *pre = head->prev;
    tagBLOCK *tail = loop->tail;
    Tuple *u = pre->first;
    do
        u = u->next;
    while (u != pre->last);
    Tuple *back = tail->last->prev;
    if (KindOf(back) != TK_BRANCH || !IsUncondBranch(back))
        return 0;
    if (!GrFindEdge((tagGRAPHNODE *)tail, (tagGRAPHNODE *)head))
        return 0;
    if (!LgHasZtripTest(loop, head)) {
        if (tls_0.profileMode == 2) {
            Tuple *jcc = head->last->prev;
            if (KindOf(jcc) == TK_BRANCH && !IsUncondBranch(jcc) && jcc->opcode != 0x54d)
                PogoProbeZeroTripTest(func, jcc, 0);
        }
        return 0;
    }
    if (!LgUsefulZtripTest(func, loop, head, tail))
        return 0;
    Tuple *jcc = head->last->prev;
    if (LgDontDupLoopTest(head))
        return 0;
    Tuple *exitLabel = BranchLabel(jcc);
    Tuple *cmp = ((FLAGSYM *)jcc->src->next->sym)->def;
    tagBLOCK *exitBlock = (tagBLOCK *)exitLabel->block;
    Tuple *between = 0;
    if (cmp->next != jcc && LgIsLoopBody(func->loops, exitBlock))
        return 0;
    back = tail->last->prev;
    if (ProfileMode() == 1) {
        PogoPreProbeZeroTripTest(head);
        PogoProbeZeroTripTest(func, jcc, 0);
        return 0;
    }
    if (ProfileMode() == 2) {
        Tuple *end = head->last;
        tagPROBEINFO *probe = (tagPROBEINFO *)end->prev->block;
        if (!PogoLookupBranchInfoFromData(probe->site, probe->id, 1, (POGOBRANCHTYPE)probe->count)) {
            tagPOGOBRANCHINFO *info = PogoLookupBranchInfo(probe);
            if (info && info->field_14 == 0 && PogoBranchStatusIsLive(PogoGetBranchStatus(probe)))
                return 0;
        }
        for (Tuple *t = NextOf(head->first); t != end;) {
            Tuple *n = t->next;
            if (KindOf(t) == TK_PROBE && t->opcode == OP_ZTRIPPROBE)
                Tuple::Remove(t, 0);
            t = n;
        }
    }
    if (cmp->next != jcc) {
        // code between the compare and the branch: it moves to the exit, which gets a block of its own
        between = cmp->next;
        jcc->prev->next = 0;
        cmp->next = jcc;
        jcc->prev = cmp;
        tagBLOCK *nb = FgSplitBlock(func, exitBlock->prev, exitBlock->first);
        nb->loop = nb->next->loop;
        exitLabel = Tuple::MakeLabel(newlabel());
        exitLabel->block = nb;
        Tuple::InsertAfter(nb->first, exitLabel);
        Tuple::ReplaceBranchTarget(jcc, exitLabel, 0);
        tagARC *exitArc = (tagARC *)GrFindEdge((tagGRAPHNODE *)head, (tagGRAPHNODE *)nb->next);
        FgChangeSink(exitArc, nb, func);
        FgAddArc(func, nb, nb->next);
    }
    // the head's test moves to the end of the block before the loop
    jcc->next = 0;
    Tuple::InsertListAfter(PrevOf(pre->last), NextOf(NextOf(head->first)), 0);
    head->first->next->next = head->last;
    head->last->prev = NextOf(head->first);
    for (tagARC *a = head->succs; a;) {
        tagARC *n = a->nextSucc;
        if (a->dst != head->next)
            FgChangeSource(a, pre, func);
        a = n;
    }
    // a label for the copy, just before the tail's jump back; bottom is the loop's last block from here on: the tail,
    // or, when other code stands before the label, a new block for the copy
    tagBLOCK *bottom;
    Tuple *lab;
    Tuple *top = tail->first;
    if (KindOf(ReadNext(top)) == TK_LABEL && back->prev == top->next) {
        lab = ReadNext(top);
    }
    else {
        lab = Tuple::MakeLabel(newlabel());
        Tuple::InsertBefore(back, lab);
        lab->block = tail;
    }
    if (lab != NextOf(tail->first)) {
        bottom = FgSplitBlock(func, tail, lab);
        bottom->loop = tail->loop;
        for (tagARC *a = tail->succs; a;) {
            tagARC *following = a->nextSucc;
            FgChangeSource(a, bottom, func);
            a = following;
        }
        FgAddArc(func, tail, bottom);
    }
    else {
        bottom = tail;
    }
    Tuple::Remove(back, 0);
    jcc->next = 0;
    Tuple *copy = Tuple::CopyUniqueList(Tuple::FindNextInstr(NextOf(pre->first)), 0);
    jcc->next = pre->last;
    Tuple::InsertListAfter(lab, copy, 0);
    Tuple *jcc2 = bottom->last->prev;
    for (Tuple *t = NextOf(bottom->first); t != bottom->last; t = t->next)
        ItfChangeToRealIndex(t);
    Tuple::ReplaceBranchTarget(jcc2, NextOf(head->first), 0);
    Tuple::InvertCBranch(jcc2);
    jcc2->set_wasZeroTripTested(1);
    for (tagARC *a = head->preds; a;) {
        tagARC *n = a->nextPred;
        if (a->src != bottom && a->src != head->prev && !LgTransferDest(a, lab, NextOf(head->first), func))
            FgChangeSink(a, bottom, func);
        a = n;
    }
    LgUpdateTails(loop, bottom);
    tagBLOCK *exit = FgSplitBlock(func, bottom, FgMakeGoto(BranchLabel(jcc), bottom->last));
    exit->loop = loop->parent;
    if (loop->parent && loop->parent->tail == bottom)
        LgUpdateTails(loop->parent, exit);
    FgAddArc(func, bottom, exit);
    FgAddArc(func, exit, (tagBLOCK *)BranchLabel(jcc)->prev->block);
    if (between) {
        Tuple *betweenCopy = Tuple::CopyUniqueList(between, 0);
        Tuple::InsertListAfter(exitLabel, betweenCopy, 0);
        Tuple::InsertListAfter(NextOf(head->first), between, 0);
    }
    if (tls_0.profileMode != 0)
        PogoProbeZeroTripTest(func, jcc, jcc2);
    loop->flags |= 2;
    return 1;
}
