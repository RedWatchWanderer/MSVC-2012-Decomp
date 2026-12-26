// build: ltcg
// MscQuestionToAbs from misc.obj: x < 0 ? -x : x becomes the intrinsic for the absolute value.

struct tagSYM;
struct tagSYMBOL { char field_0[0x10]; int field_10; };
struct s_realt { double value; };
extern "C" int __cdecl memcmp(const void *a, const void *b, unsigned int size);

// The real body (src/fmath/fmexact_match.cpp): the original passes both arguments in registers, which the link does
// when it sees the callee.
extern "C" __declspec(noinline) int __cdecl _FMexact_match(const s_realt *a, const s_realt *b)
{
    return memcmp(&a->value, &b->value, sizeof(double)) == 0;
}
class Tuple;
typedef void (__fastcall *INSERTFN)(Tuple *, Tuple *);

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

class TupleType {
public:
    unsigned bits;
    TupleType() : bits(0) {}
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
};

class Tuple {
public:
    void *vtable;                   // 0x00
    Tuple *next;                    // 0x04
    int opcode;                     // 0x08
    unsigned char kind;             // 0x0c
    unsigned char flags;            // 0x0d
    unsigned short field_e;
    TupleType type;                 // 0x10
    char field_14[0x10];
    tagSYM *sym;                    // 0x24
    __int64 value;                  // 0x28
    Tuple *src;                     // 0x30
    Tuple *dst;                     // 0x34
    int field_38;
    unsigned char condition;        // 0x3c
    char field_3d[0xb];
    unsigned short intrinsic;       // 0x48, of an intrinsic

    // A floating constant has its value at +0x24, in the place of the symbol.
    const s_realt *Real() const { return (const s_realt *)&sym; }

    static int CmpLeafs(Tuple *a, Tuple *b);
    static int CmpInstrs(Tuple *a, Tuple *b);
    static Tuple *UnlinkDst(Tuple *t, Tuple *dst);
    static Tuple *UnlinkSrc(Tuple *t, Tuple *src);
    static Tuple *AppendDst(Tuple *t, Tuple *dst);
    static void InsertBefore(Tuple *t, Tuple *where);
    static Tuple *MakeTmpReg(TupleType type);
    static Tuple *MakeTmpUnary(unsigned long opcode, TupleType type, Tuple *src, INSERTFN insert, Tuple *where);
    static Tuple *MakeUnary(unsigned long opcode, TupleType type, Tuple *dst, Tuple *src, INSERTFN insert,
                            Tuple *where);
    static Tuple *MakeIntrinsic(unsigned long opcode, TupleType type, Tuple *dst, Tuple *a, Tuple *b, Tuple *c,
                                Tuple *d, unsigned short intrinsic, INSERTFN insert, Tuple *where);
};

struct tagSYM {
    TupleType type;                 // 0x00
    char field_4[8];
    tagSYMBOL *symbol;              // 0x0c
    char field_10[8];
    Tuple *definition;              // 0x18
};

extern s_realt Flzero;
int MdmHoistIntrinsicCalls(unsigned short intrinsic);
void SduRemoveTree(Tuple *t);
void SymSetSyDef(tagSYM *sym, Tuple *definition);

// A simplified body (the real one is in src/tuple/makeintrinsic.cpp). Like the real one it does not read its first
// argument, so the link leaves that one out of the call.
__declspec(noinline) Tuple *Tuple::MakeIntrinsic(unsigned long, TupleType type, Tuple *dst, Tuple *a, Tuple *b, Tuple *c,
                                                 Tuple *d, unsigned short intrinsic, INSERTFN insert, Tuple *where)
{
    Tuple *t = MakeUnary(0x553, type, dst, a, 0, 0);
    t->intrinsic = intrinsic;
    if (b)
        t->src->next = b;
    if (c)
        t->src->next->next = c;
    if (d)
        t->src->next->next->next = d;
    if (insert)
        insert(where, t);
    return t;
}

static __forceinline __int64 ValueOf(Tuple *constant) { return constant->value; }

static __forceinline int IsRegister(Tuple *leaf)
{
    int mask = 1 << leaf->kind & 6;
    if (!mask)
        return 0;
    return mask;
}

static __forceinline bool IsDefined(Tuple *leaf)
{
    tagSYM *sym = leaf->sym;
    if (!sym->definition)
        return false;
    __assume(sym != 0);
    __assume(leaf != 0);
    return true;
}

// Two accessors with which the build reads a symbol's definition again, as the original does. Both assertions are
// always true: the definition is read through the pointer they name.
static __forceinline Tuple *DefinitionOf(tagSYM *sym)
{
    Tuple *definition = sym->definition;
    __assume(sym != 0);
    return definition;
}

static __forceinline Tuple *&DefinitionRef(tagSYM *sym)
{
    Tuple *&definition = sym->definition;
    __assume(&definition != 0);
    return definition;
}

static __forceinline void SetDefinition(Tuple *leaf, Tuple *definition)
{
    if (leaf->sym->symbol->field_10)
        SymSetSyDef(leaf->sym, definition);
    else
        leaf->sym->definition = definition;
}

// The same, but the leaf's symbol is read again for the call or the store.
static __forceinline void SetNewDefinition(Tuple *leaf, Tuple *definition)
{
    if (leaf->sym->symbol->field_10) {
        _ReadWriteBarrier();
        SymSetSyDef(leaf->sym, definition);
    } else {
        _ReadWriteBarrier();
        leaf->sym->definition = definition;
    }
}

// @ 0x1018ed30 forced 0,70,71,1,2,6,7,8,9,3,4,5,10,13,14,15,21,22,23,24,33,34,35,36,37,47,48,49,50,52,53,54,57,58,60,65,66,68,69,51,16,19,20~,41,42,43,45,44,56,55,25,26,27,28,29,30,31,32~,59,61,63,64,39,40,46,62/11,12,17,18,38,67
// Without `apply` it only says whether the question can be replaced.
int MscQuestionToAbs(Tuple *t, int apply, Tuple **result)
{
    Tuple *dst = t->dst;
    Tuple *test = t->src;
    Tuple *yes = test->next;
    Tuple *no = t->src->next->next;
    unsigned char condition = t->condition;
    Tuple *negation, *leaf;
    if (condition == 1)
        return 0;
    if (condition == 2)
        return 0;
    if (IsRegister(yes) &&
        IsDefined(yes) &&
        yes->sym->definition->opcode == 0x516) {
        leaf = no;
        negation = DefinitionOf(yes->sym);
    } else if (IsRegister(no) &&
        IsDefined(no) &&
        no->sym->definition->opcode == 0x516) {
        leaf = yes;
        negation = DefinitionOf(no->sym);
    } else {
        return 0;
    }

    Tuple *left = test->sym->definition->src;
    Tuple *right = left->next;
    Tuple *zero, *other;
    if (left->kind == 7) {
        if (ValueOf(left))
            return 0;
        zero = left;
        other = right;
    } else if (right->kind == 7) {
        if (ValueOf(right))
            return 0;
        zero = right;
        other = left;
    } else if (left->kind == 8) {
        if (!_FMexact_match(left->Real(), &Flzero))
            return 0;
        zero = left;
        other = right;
    } else if (right->kind == 8) {
        if (!_FMexact_match(right->Real(), &Flzero))
            return 0;
        zero = right;
        other = left;
    } else {
        return 0;
    }
    if (!other)
        return 0;

    if (Tuple::CmpLeafs(leaf, negation->src) ||
        Tuple::CmpLeafs(leaf, other)) {
        if (!IsRegister(leaf))
            return 0;
        tagSYM *symbol = leaf->sym;
        if (!DefinitionRef(symbol))
            return 0;
        if (!IsRegister(negation->src))
            return 0;
        if (!IsDefined(negation->src))
            return 0;
        if (!IsRegister(other))
            return 0;
        if (!IsDefined(other))
            return 0;
        if (Tuple::CmpInstrs(symbol->definition, negation->src->sym->definition))
            return 0;
        if (Tuple::CmpInstrs(leaf->sym->definition, other->sym->definition))
            return 0;
    }

    unsigned short intrinsic;
    switch (leaf->type.bits) {
    case 0x1001: intrinsic = 0xd; break;
    case 0x1002: intrinsic = 0xe; break;
    case 0x1004: intrinsic = 0xf; break;
    case 0x1008: intrinsic = 0x32f; break;
    case 0x2001: intrinsic = 0xd; break;
    case 0x2002: intrinsic = 0xe; break;
    case 0x2004: intrinsic = 0xf; break;
    case 0x2008: intrinsic = 0x32f; break;
    case 0x5004: intrinsic = 0x10; break;
    case 0x5008: intrinsic = 0x11; break;
    default: __assume(0);
    }
    if (MdmHoistIntrinsicCalls(intrinsic))
        return 0;
    if (!apply)
        return 1;

    int negate = 0;
    if (condition == 6 ||
        condition == 4) {
        if (zero == right) {
            if (leaf == no)
                negate = 1;
        } else {
            if (leaf == yes)
                negate = 1;
        }
    } else {
        if (zero == right) {
            if (leaf == yes)
                negate = 1;
        } else {
            if (leaf == no)
                negate = 1;
        }
    }

    Tuple::UnlinkDst(t, dst);
    Tuple::UnlinkSrc(t, leaf);
    Tuple *value = Tuple::MakeTmpUnary(0x50d, leaf->type, leaf, Tuple::InsertBefore, t);
    Tuple *instr = Tuple::MakeIntrinsic(0, leaf->type, dst, value->dst, 0, 0, 0, intrinsic, Tuple::InsertBefore, t);
    if (negate) {
        Tuple::UnlinkDst(instr, dst);
        Tuple::AppendDst(instr, Tuple::MakeTmpReg(leaf->type));
        SetNewDefinition(instr->dst, instr);
        instr = Tuple::MakeUnary(0x516, leaf->type, dst, instr->dst, Tuple::InsertBefore, t);
    }
    SetDefinition(instr->dst, instr);
    *result = instr;
    SduRemoveTree(t);
    return 1;
}

// Invented callers (the DLL has many real ones): with a single caller the link would write the constant arguments into
// the two bodies above.
int CompareConstants(Tuple *a, Tuple *b)
{
    return _FMexact_match(a->Real(), b->Real());
}

Tuple *MakeCall(Tuple *t, Tuple *a, unsigned short intrinsic, INSERTFN insert)
{
    return Tuple::MakeIntrinsic(0x553, t->type, t, a, a->next, a->src, a->dst, intrinsic, insert, t->next);
}
