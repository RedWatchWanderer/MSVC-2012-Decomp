// build: ltcg
// MscClean (misc.obj): the last clean-up walk over a function's instructions. It keeps groups of registers that hold the
// same value, together with the memory operands and constants known to hold it too, and uses them to replace operands
// by cheaper registers, to drop copies whose value is there already, and to shorten loads of constants. On the way it
// drops branches to the next instruction.
struct tagSYM;
struct tagSYMBOL;
struct tagBV;
enum tagMEMPOOL { MEMPOOL_ZERO = 0 };

class TupleType {
public:
    unsigned bits;                      // bits 0..11 the size in bytes, 12..16 the base type
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    static bool EquivType(const TupleType &a, const TupleType &b);
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    __forceinline unsigned short Size() const { return (unsigned short)bits & 0xfff; }
};

// The size, read in place (the member function gives the shift another place).
#define SIZE(type) ((unsigned short)(type).bits & 0xfff)

class Tuple {
public:
    void *vtable;                       // 0x00
    Tuple *next;                        // 0x04
    unsigned long opcode;               // 0x08
    unsigned char kind;                 // 0x0c
    unsigned char flags;                // 0x0d
    unsigned char field_e;              // 0x0e
    unsigned char condition;            // 0x0f
    TupleType type;                     // 0x10
    int field_14;                       // 0x14
    union { Tuple *prev; Tuple *link; };        // 0x18: of an operand in a group's list: the next one
    unsigned operandFlags;              // 0x1c
    unsigned short line;                // 0x20
    unsigned short field_22;            // 0x22
    union { int field_24; tagSYM *sym; tagSYMBOL *labelSym; tagBV *bv; };       // 0x24
    union { __int64 value; struct { union { int field_28; tagSYM *reg; }; tagSYM *indirectSym; }; };    // 0x28, 0x2c
    Tuple *src;                         // 0x30
    Tuple *dst;                         // 0x34
    int field_38;                       // 0x38
    Tuple *condSetterList;              // 0x3c

    unsigned char get_kind();
    TupleType &get_tupleType();

    static Tuple *FindNext(Tuple *t, unsigned char kind);
    static Tuple *FindNextInstr(Tuple *t);
    static Tuple *FindSrcRegInterf(Tuple *t, tagSYM *reg);
    static Tuple *FindDstRegInterf(Tuple *t, tagSYM *reg);
    static int HasBranchLabel(Tuple *t);
    static void InvertCBranch(Tuple *t);
    static void ReplaceBranchTarget(Tuple *t, Tuple *target, int);
    static void RemoveBranch(Tuple *t);
    static void Remove(Tuple *t, int how);
    static Tuple *MakeReg(unsigned long op, TupleType type, tagSYM *a, tagSYM *b);
    static Tuple *ReplaceSrc(Tuple *t, Tuple *oldOpnd, Tuple *newOpnd);
    static int CmpLeafs(Tuple *a, Tuple *b);
    static Tuple *Copy(Tuple *t, tagMEMPOOL pool);
};

#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[0x37];
    Tuple *label;                       // 0x37
};
#pragma pack(pop)

struct tagSYM {
    TupleType type;                     // 0x00
    char field_4[4];
    unsigned char kind;                 // 0x08
    char field_9[3];
    tagSYM *base;                       // 0x0c: the whole register, or a memory symbol's variable
    char field_10[0x10];
    unsigned number;                    // 0x20
    int size;                           // 0x24: a register's, in bits
    int offset;                         // 0x28: a register's, in bits
    char field_2c[8];
    tagSYM *nextMember;                 // 0x34: the next register with the same value
    tagSYM *nextGroup;                  // 0x38
    Tuple *uses;                        // 0x3c: the operands with the same value
    char field_40[0x64 - 0x40];
};

struct tagSBV {
    tagSBV *next;
    unsigned long firstBit;
    unsigned __int64 bits;
};

struct tagBV {
    tagSBV *head;
};

struct tagBLOCK {
    char field_0[0x1c];
    Tuple *first;                       // 0x1c
};

struct tagFGRAPH {
    tagBLOCK *first;                    // 0x00
};

struct tagFUNC {
    char field_0[8];
    tagFGRAPH *graph;                   // 0x08
    char field_c[0x3c];
    int firstLine;                      // 0x48
};

struct ThreadState {
    char field_0[0xdcb0];
    unsigned line;                      // 0xdcb0
    char field_dcb4[8];
    unsigned relativeLine;              // 0xdcbc
    char field_dcc0[0xdd08 - 0xdcc0];
    int favorSpeed;                     // 0xdd08
    char field_dd0c[0x113f4 - 0xdd0c];
    tagSYM *registers;                  // 0x113f4
};

__declspec(thread) ThreadState tls_0;
extern const unsigned char Opcode_numdsts[];
extern const unsigned __int64 BIT_masks[];
extern const TupleType g_103e7370, g_103e736c, g_103e7368;

void MdmInitClean();
void MdmEndClean();
int MdmOptimizeVMInstr(Tuple *t);
int MdmOptimizeRedundantMoveZero(Tuple *t);
int MdmCanReplaceOperandWithReg(Tuple *t, Tuple *opnd, tagSYM *reg);
unsigned long MapOpcode(unsigned long op);
int MscCanReplaceMemWithReg(Tuple *t, Tuple *use, tagSYM *reg, int isReg);
tagSYM *RegGetSubReg(tagSYM *reg, int regSizeBits, int offset);
void MdmFixOpcodeForMemToReg(Tuple *t, Tuple *src);
int MdmReplaceImmedWithReg(Tuple *t, Tuple *imm, tagSYM *reg);
Tuple *MdmRemoveOrModifyDef(Tuple *t, tagSYM *sym);
int MdmShortenLoadImmedWithReg(Tuple *t, Tuple *known, tagSYM *reg);

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

// Checked reads. A read through a pointer means that the pointer is not null; said as a hint behind the load, it keeps the
// loaded value apart from the test that uses it.
static __forceinline unsigned char KindOf(Tuple *t)
{
    unsigned char kind = t->kind;
    __assume(t != 0);
    return kind;
}

// The barrier only makes c2 load the kind into a register before the test instead of comparing it in memory.
static __forceinline bool IsReg(Tuple *t)
{
    unsigned char kind = t->kind;
    _ReadWriteBarrier();
    return kind == 1;
}

static __forceinline __int64 ValueOf(Tuple *t)
{
    __int64 value = t->value;
    __assume(t != 0);
    return value;
}

// Fields that only one kind of operand has.
static __forceinline int AddrOf(Tuple *t)
{
    return KindOf(t) == 3 ? t->field_24 : 0;
}

static __forceinline tagSYM *RegOf(Tuple *t)
{
    __assume(t->kind == 1);
    return t->reg;
}

static __forceinline ThreadState *State()
{
    ThreadState *state = &tls_0;
    __assume(state != 0);
    return state;
}

static __forceinline unsigned short LineOf(Tuple *t)
{
    unsigned short line = t->line;
    __assume(t != 0);
    return line;
}

static __forceinline bool RegsOverlap(tagSYM *a, tagSYM *b)
{
    return a == b || (a->offset < b->offset + b->size && b->offset < a->offset + a->size);
}

// Bodies of small callees, as the whole-program link saw them: the caller then knows which registers they leave alone.
// Their proven texts are in src/ssapeeps/encoding.cpp, src/tuple/search.cpp and src/misc/.
__declspec(noinline) unsigned char Tuple::get_kind() { return kind; }
__declspec(noinline) TupleType &Tuple::get_tupleType() { return type; }

__declspec(noinline) Tuple *Tuple::FindNextInstr(Tuple *t)
{
    for (t = t->next; t; t = t->next)
        if (t->flags & 1)
            return t;
    return 0;
}

__declspec(noinline) int Tuple::HasBranchLabel(Tuple *t)
{
    Tuple *src = t->src;
    int found = 0;
    unsigned char kind = src->kind;
    __assume(src != 0);
    if (kind == 4 && src->sym->kind == 3 && src->labelSym->label)
        found = 1;
    return found;
}

__declspec(noinline) unsigned char SbvTestBit(tagBV *bv, unsigned long bit)
{
    tagSBV *node = bv->head;
    unsigned long first = bit & ~63;
    while (node && node->firstBit < first)
        node = node->next;
    if (!node || node->firstBit != first)
        return 0;
    return (node->bits & BIT_masks[bit & 63]) != 0;
}

// Is `t` an operand of that kind, and the same one?
static __forceinline bool SameField38(Tuple *src, Tuple *t)
{
    return KindOf(t) == 6 && src->field_38 == t->field_38;
}

// The symbol of a memory operand, read again every time.
static __forceinline tagSYM *SymAt(Tuple *t)
{
    __assume(t->kind == 2);
    return t->sym;
}

static __forceinline bool SameSym(tagSYM *sym, Tuple *t)
{
    return KindOf(t) == 2 && sym->base == SymAt(t)->base && sym->offset == SymAt(t)->offset;
}

static __forceinline bool SameImmed(Tuple *t, Tuple *immed)
{
    return KindOf(t) == 7 && ValueOf(t) == ValueOf(immed);
}

// The next ones are short stand-ins. What counts is that c2 sees functions that only read.
__declspec(noinline) int SymCmpSym(tagSYM *a, tagSYM *b)
{
    if (a == b)
        return 0;
    if (!a || !b)
        return a ? 1 : -1;
    return a->number < b->number ? -1 : 1;
}

__declspec(noinline) int Tuple::CmpLeafs(Tuple *a, Tuple *b)
{
    if (a == b)
        return 0;
    if (!a || !b)
        return a ? 1 : -1;
    if (a->kind != b->kind)
        return a->kind < b->kind ? -1 : 1;
    if (a->kind == 6) {
        int order = CmpLeafs(a->src, b->src);
        return order ? order : CmpLeafs(a->dst, b->dst);
    }
    return SymCmpSym(a->sym, b->sym);
}

__declspec(noinline) int ItfPartialInterf(Tuple *a, Tuple *b)
{
    for (; a && b; a = a->src, b = b->src)
        if (a->kind == b->kind && (a->reg == b->reg || a->sym == b->sym))
            return 1;
    return 0;
}

__declspec(noinline) Tuple *Tuple::FindSrcRegInterf(Tuple *t, tagSYM *reg)
{
    tagSYM *base = reg->base;
    Tuple *p;
    for (p = t->src; p; p = p->next) {
        if (p->kind == 1 && p->reg && p->reg->base == base && RegsOverlap(p->reg, reg))
            break;
        if (p->kind == 10 && SbvTestBit(p->bv, base->number))
            break;
    }
    return p;
}

__declspec(noinline) Tuple *Tuple::FindDstRegInterf(Tuple *t, tagSYM *reg)
{
    tagSYM *base = reg->base;
    Tuple *p;
    for (p = t->dst; p; p = p->next) {
        if (p->kind == 1) {
            if (p->reg && p->reg->base == base && RegsOverlap(p->reg, reg))
                break;
        } else if (p->kind == 10 && SbvTestBit(p->bv, base->number)) {
            break;
        }
    }
    return p;
}

__declspec(noinline) int MdmCanShortenLoadImmedWithReg(Tuple *t, Tuple *known, tagSYM *reg)
{
    __int64 diff = t->src->value - known->value;
    if ((unsigned __int64)(diff + 0x80) > 0xff || reg->size < 32)
        return 0;
    return (diff == 0) * 2 + 2 - (reg->base->number >= 9 && reg->base->number <= 16);
}

__declspec(noinline) unsigned PpSsaRegEncodingCost(unsigned long reg)
{
    if (reg < 5)
        return 1;
    if (reg <= 0x10 || (reg > 0x77 && (reg <= 0x7f || reg - 0x98 <= 7)))
        return 2;
    return 1;
}

__declspec(noinline) tagSYM *MscFindGroup(tagSYM *sym, tagSYM *groups)
{
    for (; groups; groups = groups->nextGroup)
        for (tagSYM *member = groups; member; member = member->nextMember)
            if (member == sym)
                return groups;
    return 0;
}

static __forceinline tagSYM *FindGroup(tagSYM *sym, tagSYM *groups)
{
    for (; groups; groups = groups->nextGroup)
        for (tagSYM *member = groups; member; member = member->nextMember)
            if (member == sym)
                return groups;
    return 0;
}

static __forceinline int OpndNotValid(Tuple *operand, Tuple *written)
{
    if (KindOf(written) != 1)
        return ItfPartialInterf(written, operand);
    if (KindOf(operand) == 6) {
        tagSYM *base = RegOf(written)->base;
        Tuple *leaf = operand->src;
        if (leaf && leaf->kind == 1 && leaf->reg->base == base)
            return 1;
        leaf = operand->dst;
        if (leaf && leaf->reg->base == base)
            return 1;
    }
    return 0;
}

__declspec(noinline) int MemOpndNotValid(Tuple *operand, Tuple *written)
{
    return OpndNotValid(operand, written);
}

__declspec(noinline) tagSYM *AddToGroups(tagSYM *groups, tagSYM *sym, Tuple *use)
{
    tagSYM *group = FindGroup(sym, groups);
    if (!group) {
        sym->nextMember = 0;
        sym->nextGroup = groups;
        use->link = 0;
        groups = sym;
        sym->uses = use;
    } else {
        use->link = group->uses;
        do {
            group->uses = use;
            group = group->nextMember;
        } while (group);
    }
    return groups;
}

// A stand-in for MdmGetLoadedImmed (src/lower/savant_b48.cpp): it stores through `res` and does not keep the address.
__declspec(noinline) Tuple *MdmGetLoadedImmed(Tuple *t, tagSYM **res)
{
    if (t->opcode != 0x13b || t->dst->kind != 1)
        return 0;
    *res = t->dst->reg;
    return t->src;
}

// A branch with a condition. (The number tells the calls apart: every call has run counts of its own.)
template <int Site> static __forceinline bool IsCondBranch(Tuple *t)
{
    if (t->condSetterList)
        return true;
    return t->opcode == 0x54d ||
           (t->opcode > 0x5bb && !(t->opcode >= 0x71d || t->opcode == 0x627 || t->opcode == 0x63f ||
                                   t->opcode == 0x6ae || t->opcode == 0x6af));
}

static __forceinline Tuple *BranchTarget(Tuple *t)
{
    return t->src->labelSym->label;
}

// An operand's type. In the first copy test the original keeps the operand in a register of its own, in the others not.
template <int Site> static __forceinline const TupleType &TypeOf(Tuple *t)
{
    if (Site == 0)
        __assume(t != 0);
    return t->type;
}

// A vector type, or one of the base types 12 to 14 when it fits an XMM register.
template <int Site> static __forceinline int IsVectorType(const TupleType &type)
{
    return TupleType::EquivType(type, g_103e7370) || TupleType::EquivType(type, g_103e736c) ||
           TupleType::EquivType(type, g_103e7368) ||
           (type.BaseType() == 12 && type.Size() <= 16) ||
           (type.BaseType() == 13 && type.Size() <= 16) ||
           (type.BaseType() == 14 && type.Size() <= 16);
}

// MscIsTupCopy (src/misc/istupcopy.cpp).
template <int Site> static __forceinline int IsTupCopy(Tuple *t, unsigned long opcode)
{
    switch (opcode) {
    case 0x13b: case 0x13c: case 0x13d: case 0x142: case 0x143:
    case 0x15e: case 0x15f: case 0x326: case 0x327: case 0x32a:
    case 0x344: case 0x345:
        return 1;
    case 0x32b:
        return 1;
    case 0x151: case 0x33c:
        if (!IsVectorType<0>(TypeOf<Site>(t->src)) || !IsVectorType<0>(TypeOf<Site>(t->dst)))
            return 0;
        // fall through
    case 0x154: case 0x159: case 0x33e: case 0x342:
        if (t->type.Size() < 16)
            return 1;
        break;
    }
    return 0;
}

// Whether `group` can stand for the memory operand `src`: is `def` the same operand, and does the instruction take the
// register? (Each kind asks for itself: the original has the arguments of that call twice.)
static __forceinline int CanReplaceMem(Tuple *t, Tuple *src, Tuple *def, tagSYM *group)
{
    if (src->get_kind() == 2) {
        if (KindOf(def) != 2 || !SameSym(src->sym, def))
            return 0;
        return MscCanReplaceMemWithReg(t, src, group, 1);
    }
    if (KindOf(def) != 6 || !SameField38(src, def) ||
        ((def->operandFlags ^ src->operandFlags) & 0xf) != 0 ||
        SymCmpSym(src->indirectSym, def->indirectSym) != 0 ||
        Tuple::CmpLeafs(src->src, def->src) != 0 || Tuple::CmpLeafs(src->dst, def->dst) != 0)
        return 0;
    return MscCanReplaceMemWithReg(t, src, group, 1);
}

// A stand-in: the caller has to see that the callee only reads, and that it uses ecx.
__declspec(noinline) bool TupleType::EquivType(const TupleType &a, const TupleType &b)
{
    return a.BaseType() == b.BaseType() && a.Size() == b.Size();
}

static __forceinline int IsIntegral(const TupleType &type)
{
    int mask = (1 << type.BaseType()) & 0x1e;
    __assume(mask <= 0x1e);
    return mask;
}

// The base type, read where it is asked for.
static __forceinline unsigned BaseOf(const TupleType &type)
{
    unsigned base = type.BaseType();
    __assume(&type != 0);
    return base;
}

// (Both reads are needed: with one the compiler makes a `sete` of the test, the original branches.)
static __forceinline int Is15(const TupleType &type, unsigned base)
{
    return base == 15 && BaseOf(type) == 15;
}

// Whether a use of memory with type `use` may read a register that was stored there with type `def`.
static __forceinline bool CompatibleTypes(const TupleType &use, const TupleType &def, tagSYM *reg, unsigned short useSize)
{
    if ((use.BaseType() == 5) != (def.BaseType() == 5))
        return false;
    if (Is15(use, BaseOf(use)) != Is15(def, BaseOf(def)))
        return false;
    if (IsVectorType<1>(use) != IsVectorType<1>(def))
        return false;
    if ((reg->type.bits & 0x1f000) != 0x5000)
        return true;
    return useSize <= 8;
}

// The same, with sizes and types that fit as well.
static __forceinline bool CanReadFromGroup(Tuple *t, Tuple *src, Tuple *def, tagSYM *group)
{
    if (!CanReplaceMem(t, src, def, group))
        return false;
    if (src->type.Size() > def->type.Size())
        return false;
    if (src->type.Size() != def->type.Size() && (!IsIntegral(src->type) || !IsIntegral(def->type)))
        return false;
    return CompatibleTypes(src->get_tupleType(), def->type, group, src->type.Size());
}

// Replaces one source operand of `t` by a register of the groups. True when it did; `next` is then where to go on.
static __forceinline bool ReplaceSource(Tuple *t, tagSYM *groups, tagSYM *&reg, Tuple *&next)
{
    for (Tuple *src = t->src; src; src = src->next) {
        tagSYM *g;
        Tuple *def;
        switch (src->kind) {
        case 1:
            reg = src->reg;
            g = FindGroup(reg, groups);
            if (g && reg != g && g->base->number != 5 &&
                PpSsaRegEncodingCost(reg->base->number) >= PpSsaRegEncodingCost(g->base->number) &&
                MdmCanReplaceOperandWithReg(t, src, g)) {
                Tuple::ReplaceSrc(t, src, Tuple::MakeReg(0x4fb, src->type, g, g));
                if (t->opcode == 0x13b && t->type.Size() == 8 && reg->size == 0x40 && g->size == 0x80 &&
                    g->number >= 0x90 && g->number <= 0xbf) {
                    t->src->type.bits = (t->src->type.bits & 0xfffff010) | 0x10;
                    t->opcode = MapOpcode(0x151);
                }
                next = t;
                return true;
            }
            break;
        case 2:
        case 6:
            if ((src->operandFlags & 0x100) || t->opcode == 0x13e)
                break;
            def = 0;
            for (g = groups; g; g = g->nextGroup) {
                for (def = g->uses; def; def = def->link)
                    if (CanReadFromGroup(t, src, def, g))
                        break;
                if (def)
                    break;
            }
            if (def) {
                int offset = g->offset / 8 * 8;
                tagSYM *sub = RegGetSubReg(g, SIZE(src->type) * 8, offset);
                Tuple::ReplaceSrc(t, src, Tuple::MakeReg(0x4fb, src->type, sub, sub));
                Tuple *before = t->prev;
                MdmFixOpcodeForMemToReg(t, src);
                next = before->next;
                return true;
            }
            break;
        case 3:
            def = 0;
            for (g = groups; g; g = g->nextGroup) {
                for (def = g->uses; def; def = def->link)
                    if (KindOf(def) == 3 && AddrOf(def) == src->field_24)
                        break;
                if (def)
                    break;
            }
            if (def) {
                Tuple::ReplaceSrc(t, src, Tuple::MakeReg(0x4fb, src->type, g, g));
                next = t;
                return true;
            }
            break;
        case 7:
            def = 0;
            for (g = groups; g; g = g->nextGroup) {
                for (def = g->uses; def; def = def->link)
                    if (KindOf(def) == 7 && SameImmed(def, src))
                        break;
                if (def)
                    break;
            }
            if (def && MdmReplaceImmedWithReg(t, src, g)) {
                next = t;
                return true;
            }
            break;
        }
    }
    return false;
}

// Whether the register that `dst` writes and `b` share bits.
static __forceinline bool Overlaps(Tuple *dst, tagSYM *b)
{
    return RegOf(dst) == b || (RegOf(dst)->offset < b->offset + b->size &&
                                b->offset < RegOf(dst)->offset + RegOf(dst)->size);
}

static __forceinline bool Writes(Tuple *dst, tagSYM *reg)
{
    return (dst->kind == 1 && dst->reg->base == reg->base && Overlaps(dst, reg)) ||
           (dst->kind == 0xa && SbvTestBit(dst->bv, reg->base->number));
}

// The branch `cond` round the jump `jump`: one branch the other way round to the jump's target.
static __forceinline void JoinBranches(Tuple *cond, Tuple *jump, Tuple *&next)
{
    Tuple::InvertCBranch(cond);
    Tuple::ReplaceBranchTarget(cond, BranchTarget(jump), 0);
    Tuple::RemoveBranch(jump);
    next = cond->next;
}

// Takes the operands that `t` changes off the list of group `g`.
static __forceinline void RemoveChangedUses(Tuple *t, tagSYM *g)
{
    Tuple *prevDef = 0;
    for (Tuple *def = g->uses; def; ) {
        Tuple *nextDef = def->link;
        bool killed = false;
        if (KindOf(def) != 7 && KindOf(def) != 3)
            for (Tuple *dst = t->dst; dst; dst = dst->next)
                if (OpndNotValid(def, dst)) {
                    killed = true;
                    break;
                }
        if (!killed)
            prevDef = def;
        else if (prevDef)
            prevDef->link = nextDef;
        else {
            tagSYM *member = g;
            do {
                member->uses = nextDef;
                member = member->nextMember;
            } while (member);
        }
        def = nextDef;
    }
}

// Takes the registers that `t` writes out of group `g`, and the group out of the list when nothing is left to know. True
// when that changed the code: `next` is then where to go on.
static __forceinline bool RemoveWrittenRegs(Tuple *t, tagSYM *g, tagSYM *&prevGroup, tagSYM *nextGroup, tagSYM *&groups,
                                            int isCopy, tagSYM *&srcGroup, Tuple *&next)
{
    tagSYM *prevMember = 0;
    for (tagSYM *member = g; member; ) {
        tagSYM *nextMember = member->nextMember;
        int count = t->opcode == 0 || t->opcode >= 0x4f5 ? 100 : Opcode_numdsts[t->opcode];
        Tuple *dst = t->dst;
        bool killed = false;
        for (int i = 0; dst && i < count; dst = dst->next, ++i)
            if (Writes(dst, member)) {
                killed = true;
                break;
            }
        if (killed) {
            if (dst == t->dst) {
                Tuple *changed = MdmRemoveOrModifyDef(t, member);
                if (changed) {
                    next = changed;
                    if (changed->kind == 0x11 && !IsCondBranch<3>(changed) && Tuple::HasBranchLabel(changed) &&
                        !(changed->flags & 8)) {
                        Tuple *cond = changed->prev;
                        if (cond->kind == 0x11 && IsCondBranch<4>(cond) && cond->opcode != 0x54d &&
                            changed->next->kind == 0x1a && BranchTarget(cond) == changed->next)
                            JoinBranches(cond, changed, next);
                    }
                    return true;
                }
            }
            if (prevMember)
                prevMember->nextMember = nextMember;
            else if (nextMember) {
                if (prevGroup)
                    prevGroup->nextGroup = nextMember;
                else
                    groups = nextMember;
                nextMember->nextGroup = nextGroup;
                g = nextMember;
            } else {
                if (prevGroup)
                    prevGroup->nextGroup = nextGroup;
                else
                    groups = nextGroup;
                return false;
            }
        } else
            prevMember = member;
        member = nextMember;
    }
    if (!g->uses && !g->nextMember) {
        if (prevGroup)
            prevGroup->nextGroup = nextGroup;
        else
            groups = nextGroup;
        if (isCopy && srcGroup == g)
            srcGroup = 0;
    } else
        prevGroup = g;
    return false;
}

static __forceinline bool RemoveWritten(Tuple *t, tagSYM *&groups, int isCopy, tagSYM *&srcGroup, Tuple *&next)
{
    tagSYM *prevGroup = 0;
    tagSYM *nextGroup;
    for (tagSYM *g = groups; g; g = nextGroup) {
        RemoveChangedUses(t, g);
        nextGroup = g->nextGroup;
        if (RemoveWrittenRegs(t, g, prevGroup, nextGroup, groups, isCopy, srcGroup, next))
            return true;
    }
    return false;
}

static __forceinline int HasOpcode595(tagFUNC *func)
{
    for (Tuple *p = Tuple::FindNext(func->graph->first->first, 0x16); p; p = Tuple::FindNext(p, 0x16))
        if (p->opcode == 0x595)
            return 1;
    return 0;
}

static __forceinline bool IsUsedSoon(Tuple *t, tagSYM *reg)
{
    if (tls_0.favorSpeed) {
        Tuple *scan = t;
        for (int i = 0; i < 4; ++i) {
            scan = Tuple::FindNextInstr(scan);
            if (!scan || scan->kind == 0xe || scan->kind == 0x11)
                break;
            if (Tuple::FindSrcRegInterf(scan, reg))
                return true;
        }
    }
    return false;
}

static __forceinline bool WritesStackPointer(Tuple *t, unsigned long opcode)
{
    return opcode == 0x13b && KindOf(t->dst) == 1 && Tuple::FindDstRegInterf(t, &tls_0.registers[1]);
}

// Writes the load of a constant as an instruction on a register that holds a constant close to it.
static __forceinline void ShortenLoad(Tuple *t, unsigned long opcode, tagSYM *groups, int inRegion)
{
    int best = 0;
    Tuple *bestDef = 0;
    tagSYM *bestGroup = 0;
    if (!inRegion || !WritesStackPointer(t, opcode)) {
        for (tagSYM *g = groups; g; g = g->nextGroup)
            for (Tuple *def = g->uses; def; def = def->link)
                if (def->kind == 7) {
                    int score = MdmCanShortenLoadImmedWithReg(t, def, g);
                    if (score >= best) {
                        best = score;
                        bestDef = def;
                        bestGroup = g;
                    }
                }
        if (best > 0)
            MdmShortenLoadImmedWithReg(t, bestDef, bestGroup);
    }
}

static __forceinline bool IsInGroups(tagSYM *groups, Tuple *leaf)
{
    Tuple *def = 0;
    for (tagSYM *g = groups; g; g = g->nextGroup) {
        for (def = g->uses; def; def = def->link)
            if (def == leaf)
                break;
        if (def)
            return true;
    }
    return false;
}

// Whether t puts a constant into a register: `immed` is the constant, `reg` the register.
static __forceinline bool LoadsImmed(Tuple *t, tagSYM *groups, int inRegion, Tuple *&immed, tagSYM *&reg)
{
    unsigned long opcode = t->opcode;
    tagSYM *defReg;
    if (opcode == 0x13b && t->src->kind == 7 && t->dst->kind == 1 && t->dst->reg && t->dst->reg->kind == 1 &&
        t->type.Size() >= 4 && t->src->value == (int)t->src->value && !IsUsedSoon(t, defReg = RegOf(t->dst))) {
        immed = t->src;
        reg = defReg;
        ShortenLoad(t, t->opcode, groups, inRegion);
        return true;
    }
    immed = MdmGetLoadedImmed(t, &reg);
    return immed != 0;
}

// The value `source` is one more that the group of `reg` holds.
// (The do-while is there for the code: it keeps the end of the loop body in MscClean a block of its own. In the original the
// `continue`s and the turns that reach the end jump to different places; as a plain statement here both go to one.)
#define ADD_TO_GROUPS(reg, source)                     \
    do {                                               \
        groups = AddToGroups(groups, (reg), (source)); \
    } while (0)

// @ 0x1013fa90 open 85% built for speed with the profile in the original; loop ends as in the original; with counts (some of them chosen, not measured), a block order and other choices given, only the place of one reload differs (1013fd06)
void MscClean(tagFUNC *func)
{
    tagSYM *groups = 0;
    int isCopy = 0;
    tagSYM *srcGroup;
    tagSYM *srcReg;
    tagSYM *dstReg;
    tagSYM *reg;
    Tuple *next;
    int inRegion = HasOpcode595(func);

    MdmInitClean();
    for (Tuple *t = func->graph->first->first; t; t = next) {
        State()->relativeLine = LineOf(t);
        if (LineOf(t))
            State()->line = LineOf(t) + func->firstLine;
        next = t->next;
        if (!(t->flags & 1)) {
            if (t->kind == 0x1a)
                groups = 0;
            if (t->kind == 0x16 && t->opcode == 0x595)
                inRegion = 0;
            continue;
        }

        MdmOptimizeVMInstr(t);
        if ((t->opcode == 0x154 || t->opcode == 0x159 || t->opcode == 0x342 || t->opcode == 0x33e) &&
            t->dst->kind == 1 && t->src->kind == 1 && t->dst->reg->base == t->src->reg->base) {
            Tuple::Remove(t, 0);
            continue;
        }
        if (MdmOptimizeRedundantMoveZero(t))
            continue;

        if (KindOf(t) == 0x11 && !IsCondBranch<0>(t) && Tuple::HasBranchLabel(t) && !(t->flags & 8) &&
            BranchTarget(t) == t->next) {
            Tuple::RemoveBranch(t);
            continue;
        }
        if (KindOf(t) == 0x11 && IsCondBranch<1>(t) && t->opcode != 0x54d) {
            Tuple *jump = t->next;
            if (jump && jump->kind == 0x11 && !IsCondBranch<2>(jump) && !(jump->flags & 8) &&
                Tuple::HasBranchLabel(jump) && jump->next && jump->next->kind == 0x1a &&
                BranchTarget(t) == jump->next) {
                JoinBranches(t, jump, next);
                continue;
            }
        }

        Tuple *copyDst, *copySrc;
        if (IsTupCopy<0>(t, t->opcode) && IsReg(copyDst = t->dst) && IsReg(copySrc = t->src)) {
            srcReg = copySrc->reg;
            srcGroup = MscFindGroup(srcReg, groups);
            dstReg = copyDst->reg;
            if (srcGroup == MscFindGroup(dstReg, groups) && srcGroup) {
                Tuple::Remove(t, 0);
                continue;
            }
            isCopy = 1;
        }

        if (groups && ReplaceSource(t, groups, reg, next))
            ;
        else if (RemoveWritten(t, groups, isCopy, srcGroup, next))
            ;
        else if (isCopy) {
            isCopy = 0;
            if (srcGroup) {
                dstReg->nextMember = srcReg->nextMember;
                srcReg->nextMember = dstReg;
                dstReg->uses = srcReg->uses;
            } else {
                srcReg->nextGroup = groups;
                srcReg->nextMember = dstReg;
                dstReg->nextMember = 0;
                srcReg->uses = 0;
                groups = srcReg;
                dstReg->uses = 0;
            }
        } else if (IsTupCopy<1>(t, t->opcode) && t->dst->kind == 1 && (t->src->kind == 6 || t->src->kind == 2)) {
            if (t->src->operandFlags & 0x100)
                continue;
            if (MemOpndNotValid(t->src, t->dst))
                continue;
            dstReg = t->dst->reg;
            dstReg->nextGroup = groups;
            dstReg->nextMember = 0;
            Tuple *src = t->src;
            src->link = 0;
            groups = dstReg;
            dstReg->uses = src;
        } else {
            Tuple *immed;
            if (LoadsImmed(t, groups, inRegion, immed, reg)) {
                if (!(immed->operandFlags & 0x40) && IsInGroups(groups, immed)) {
                    Tuple *copy = Tuple::Copy(immed, MEMPOOL_ZERO);
                    copy->next = immed->next;
                    immed->next = copy;
                    immed = copy;
                }
                groups = AddToGroups(groups, reg, immed);
            } else if (IsTupCopy<2>(t, t->opcode) && t->src->kind == 1 && (t->dst->kind == 6 || t->dst->kind == 2)) {
                if (t->dst->operandFlags & 0x100)
                    continue;
                ADD_TO_GROUPS(t->src->reg, t->dst);
            }
        }
    }
    MdmEndClean();
}
