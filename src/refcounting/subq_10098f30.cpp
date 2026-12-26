// refcounting.obj: RefCounting::CompleteRefInstrFromInliner - puts the reference instruction back in front of the
// statements that were inlined for its call, and marks where they begin and end.
// build: ltcg

struct tagARGMAP {
    tagARGMAP *next;
    char field_4[8];
    int field_c;
};
class TupleType {
public:
    unsigned bits;
    TupleType(const TupleType &other) : bits(other.bits) {}
};

struct tagSYMINFO { int field_0; int field_4; };
struct tagSYM {
    char field_0[0xc];
    tagSYMINFO *info;                                   // 0x0c
    char field_10[8];
    struct Tuple *def;                                  // 0x18
};

class Tuple {
public:
    void *vtable;
    Tuple *next;                                        // 0x04
    int opcode;                                         // 0x08
    unsigned char kind;                                 // 0x0c
    unsigned char flags;
    unsigned char field_e;
    unsigned char condition;
    TupleType type;                                     // 0x10
    int field_14;
    Tuple *prev;                                        // 0x18
    unsigned operandFlags;                              // 0x1c
    unsigned short line;                                // 0x20
    unsigned short field_22;
    tagSYM *sym;                                        // 0x24
    int field_28;
    int field_2c;
    Tuple *src;                                         // 0x30
    Tuple *dst;                                         // 0x34
    int field_38;
    Tuple *where;                                       // 0x3c

    static void InsertBefore(Tuple *where, Tuple *t);
    static void InsertAfter(Tuple *where, Tuple *t);
    static void UnlinkList(Tuple *first, Tuple *last);
    static void InsertListAfter(Tuple *where, Tuple *first, Tuple *last);
    static Tuple *MakePragma(unsigned long opcode);
    static Tuple *FindUse(Tuple *t, Tuple **use);
    static void Remove(Tuple *t, int flags);
    static void Free(Tuple *t);
    static Tuple *UseLeaf(Tuple *leaf);
    static Tuple *ChangeLeafType(Tuple *leaf, TupleType type);
    static int CmpInstrs(Tuple *a, Tuple *b);
    static Tuple *MakeUnary(unsigned long opcode, TupleType type, Tuple *a, Tuple *b,
                            void (*insert)(Tuple *, Tuple *), Tuple *where);
};

Tuple *SduTreeTop(Tuple *t);
Tuple *SduTreeRoot(Tuple *t);
Tuple *SduMoveExpr(Tuple *t);

struct ThreadState {
    char field_0[0x108f1];
    bool field_108f1;
};
__declspec(thread) ThreadState tls_0;

class RefCounting {
    static Tuple *CopySdsuLeaf(Tuple *leaf, Tuple *ref, Tuple **where);
public:
    static void CompleteRefInstrFromInliner(Tuple *, Tuple *, Tuple *, Tuple *, Tuple *, tagARGMAP *);
};

// The real body, from src/tuple/list_edits.cpp. The link sees that the second argument is not used, and the caller does
// not load it.
__declspec(noinline) void Tuple::Remove(Tuple *t, int)
{
    t->prev->next = t->next;
    t->next->prev = t->prev;
    Free(t);
}

enum {
    OP_ASSIGN = 0x510,
    OP_520 = 0x520,
    OP_521 = 0x521,
    OP_522 = 0x522,
    OP_523 = 0x523,
    OP_52B = 0x52b,
    PRAGMA_BEGIN = 0x5b8,
    PRAGMA_END = 0x5b9
};

// The kind through a function of its own: c2 keeps the byte and shifts anew for each test.
static __forceinline unsigned char KindOf(Tuple *t) { return t->kind; }

// The previous tuple through a reference; this is what puts `use` into ecx below.
static __forceinline Tuple *&PrevOf(Tuple *t)
{
    Tuple *&prev = t->prev;
    __assume(&prev != 0);
    return prev;
}

static __forceinline unsigned InSet(Tuple *leaf, unsigned set)
{
    unsigned mask = (1u << KindOf(leaf)) & set;
    __assume(mask <= set);
    return mask;
}

// Kinds 1 and 2: a register, which has a symbol.
static __forceinline bool HasDefinition(Tuple *leaf)
{
    return InSet(leaf, 6) && leaf->sym->def;
}

// Kinds 5 and 6: an operand with a base (src) and an index (dst); either may be missing.
static __forceinline bool HasDefinedPart(Tuple *leaf)
{
    return InSet(leaf, 0x60) && ((leaf->src && HasDefinition(leaf->src)) || (leaf->dst && HasDefinition(leaf->dst)));
}

// `first` to `last` are the inlined statements, `result` is the call's result if it has one.
// @ 0x10098f30 forced 0,1,2,3,4,11,12,14,15,16,17,28,29,32,33,34,35,36,37,38,40,41,42,18,19,27,39,5,6,7,13/8,9,10,20,21,22,23,25,24,26,30,31; frame align pad
void RefCounting::CompleteRefInstrFromInliner(Tuple *ref, Tuple *call, Tuple *first,
                                             Tuple *last, Tuple *result, tagARGMAP *args)
{
    // The assignments to the parameters stand in front of `first`, one per entry of `args` whose field_c is 0. The
    // range takes them in, each with the definition tree of its value (SduTreeTop gives the tuple in front of the tree).
    Tuple *arg = first->prev;
    if (arg->opcode == OP_52B) {
        first = arg;
        arg = arg->prev;
    }
    for (; args; args = args->next) {
        if (args->field_c)
            continue;
        Tuple *leaf = arg->src;
        if (HasDefinedPart(leaf) || HasDefinition(leaf)) {
            SduMoveExpr(arg);
            arg = SduTreeTop(arg);
            first = arg->next;
        } else {
            first = arg;
            arg = arg->prev;
        }
    }

    // The range ends with the statement that takes the call's result. If that one has another destination than `ref`,
    // the range goes on to the instruction that uses the destination.
    if (result && ref->opcode != OP_522) {
        Tuple *top = SduTreeRoot(call->next);
        if (Tuple::CmpInstrs(ref->dst, top->dst)) {
            Tuple *use = Tuple::FindUse(top, 0);
            Tuple *scan = top->next;
            if (scan != use) {
                // The flag keeps the loop's test at the top, as in the original: with a break, a continue or the test in
                // the while, c2 copies it to the bottom.
                bool atEnd = false;
                while (!atEnd) {
                    if (scan == PrevOf(use)->next) {
                        atEnd = true;
                    } else {
                        if ((scan->flags & 1) && SduTreeRoot(scan) != use) {
                            // A flagged instruction in between that is not part of the use's tree: put `ref` back,
                            // with an empty range.
                            tls_0.field_108f1 = true;
                            Tuple::InsertBefore(first, ref);
                            Tuple::InsertBefore(first, Tuple::MakePragma(PRAGMA_BEGIN));
                            Tuple::InsertBefore(first, Tuple::MakePragma(PRAGMA_END));
                            return;
                        }
                        scan = scan->next;
                    }
                }
            }
            top = use;
        }
        last = top;
    }

    if (ref->opcode == OP_522 && result) {
        Tuple *where = last;
        Tuple *leaf = Tuple::UseLeaf(CopySdsuLeaf(ref->dst, ref, &where));
        leaf->operandFlags &= ~0x40u;
        Tuple::ChangeLeafType(leaf, result->type);
        Tuple::MakeUnary(OP_ASSIGN, result->type, result, leaf, Tuple::InsertAfter, where);
    }

    Tuple::InsertBefore(first, ref);
    SduMoveExpr(ref);
    Tuple *end = last->next;
    for (Tuple *t = first; t != end; ) {
        Tuple *next = t->next;
        if (t->opcode == PRAGMA_BEGIN || t->opcode == PRAGMA_END || t->opcode == OP_521 ||
            t->opcode == OP_520 || t->opcode == OP_522 || t->opcode == OP_523)
            Tuple::Remove(t, 0);
        t = next;
    }

    Tuple *beginPragma = Tuple::MakePragma(PRAGMA_BEGIN);
    Tuple::InsertBefore(first, beginPragma);
    Tuple *endPragma = Tuple::MakePragma(PRAGMA_END);
    Tuple::InsertAfter(last, endPragma);
    Tuple::UnlinkList(beginPragma, endPragma);
    Tuple::InsertListAfter(ref, beginPragma, endPragma);
}
