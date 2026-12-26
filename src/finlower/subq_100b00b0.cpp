// The final lowering pass over every instruction of the function (finlower.obj).
// build: /O2

struct tagBV;
class Tuple;
struct tagMOD;

// The symbol a source name stands for, as far as this file reads it.
struct tagSYMBOL {
    char field_0[0x20];
    unsigned flags;                 // 0x20
    char field_24[0x10];
    unsigned char field_34;         // 0x34
};

// A register or variable. The machine's registers are a table of these.
struct tagSYM {
    int field_0;
    tagSYMBOL *symbol;              // 0x04
    unsigned char storage;          // 0x08
    char field_9[3];
    tagSYM *base;                   // 0x0c: the widest register it is a part of
    char field_10[8];
    Tuple *uses;                    // 0x18: not null when something after it reads it
    int field_1c;
    unsigned long number;           // 0x20
    long size, offset;              // 0x24: its bits in the widest register
    Tuple *constant;                // 0x2c: the constant this symbol holds
    char field_30[0x34];
};

enum TyBaseType { TY_UNKNOWN = 0 };
enum TyFEAlign { TY_ALIGN_DEFAULT = 0 };
enum tagMEMPOOL { MEMPOOL_DEFAULT = 0 };

class TupleType {
    void Init(TyBaseType base, unsigned short size, TyFEAlign align);
public:
    unsigned bits;                  // bits 0..11: the size, bits 12..16: the base type
    TupleType() {}
    __forceinline TupleType(TyBaseType base, unsigned short size, TyFEAlign align) { Init(base, size, align); }
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    __forceinline explicit TupleType(unsigned value) : bits(value) {}
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
    __forceinline unsigned short Size() const { return (unsigned short)bits & 0xfff; }
    static bool EquivType(const TupleType &a, const TupleType &b);
};

__declspec(noinline) void TupleType::Init(TyBaseType base, unsigned short size, TyFEAlign)
{
    bits = (bits & 0xfffe0000) | ((base & 0x1f) << 12) | (size & 0xfff);
}

enum { KIND_REG = 1, KIND_EA = 5, KIND_CONST = 7, KIND_REGSET = 10, KIND_BLOCK_END = 0x18 };

class Tuple {
public:
    void *vtable;
    Tuple *next;                    // 0x04
    unsigned long opcode;           // 0x08
    unsigned char kind;             // 0x0c
    unsigned char isInstr : 1;      // 0x0d
    unsigned char field_e[2];
    TupleType type;                 // 0x10
    int field_14;
    Tuple *prev;                    // 0x18
    unsigned scale : 4;             // 0x1c: of an address leaf's index
    unsigned field_1c_4 : 4;
    unsigned isVolatile : 1;
    unsigned field_1c_9 : 23;
    unsigned short line;            // 0x20
    unsigned short field_22;
    union { tagSYM *sym; tagBV *regs; };            // 0x24
    union {
        __int64 value;              // 0x28: of a constant
        struct { tagSYM *reg; tagSYM *indirectSym; };       // 0x28, 0x2c
    };
    Tuple *src;                     // 0x30: of an address leaf, the base
    Tuple *dst;                     // 0x34: of an address leaf, the index
    long offset;                    // 0x38
    unsigned char field_3c;

    static void Remove(Tuple *t, int how);
    static void Free(Tuple *t);
    static Tuple *AppendDst(Tuple *t, Tuple *leaf);
    static Tuple *AppendSrc(Tuple *t, Tuple *leaf);
    static Tuple *InsertSrc1(Tuple *t, Tuple *leaf);
    static Tuple *InsertSrc2(Tuple *t, Tuple *leaf);
    static void RemoveSrc(Tuple *t, Tuple *leaf);
    static void RemoveDst(Tuple *t, Tuple *leaf);
    static Tuple *ReplaceSrc(Tuple *t, Tuple *old, Tuple *leaf);
    static Tuple *ReplaceDst(Tuple *t, Tuple *old, Tuple *leaf);
    static Tuple *ReplaceAndUnlinkSrc(Tuple *t, Tuple *old, Tuple *leaf);
    static void ReplaceBranchTarget(Tuple *t, Tuple *label, int);
    static unsigned char AreSameFinalLeaf(Tuple *a, Tuple *b);
    static Tuple *ChangeLeafType(Tuple *leaf, TupleType type);
    static Tuple *Copy(Tuple *t, tagMEMPOOL pool);
    static Tuple *UseLeaf(Tuple *leaf);
    static Tuple *FindDstRegInterf(Tuple *t, tagSYM *sym);
    static Tuple *FindPrev(Tuple *t, unsigned char kind);
    static __int64 FixIval(__int64 value, TupleType type);
    static void InsertBefore(Tuple *where, Tuple *t);
    static Tuple *MakeLabel(tagSYMBOL *symbol);
    static Tuple *MakePhysReg(unsigned long reg, TupleType type);
    static Tuple *MakeIntConst(TupleType type, __int64 value);
    static Tuple *MakeEa(unsigned long opcode, TupleType type, tagSYM *sym, long offset, Tuple *base, Tuple *index);
    static Tuple *MakeIndir(unsigned long opcode, TupleType type, tagSYM *sym, long offset, Tuple *base, Tuple *index,
                            unsigned int n, unsigned char cc);
    static Tuple *MakeUnary(unsigned long opcode, TupleType type, Tuple *dst, Tuple *src,
                            void (__fastcall *insert)(Tuple *, Tuple *), Tuple *where);
};

struct LoBlock {
    char field_0[0x1c];
    Tuple *first;                   // 0x1c
    Tuple *end;                     // 0x20
};
struct LoBody {
    LoBlock *first, *last;
};
struct tagFUNC {
    char field_0[8];
    LoBody *body;                   // 0x08
    char field_c[0x48 - 0xc];
    int baseLine;                   // 0x48
    char field_4c[0xe4 - 0x4c];
    unsigned flags_e4;              // 0xe4
};
struct tagMOD {
    char field_0[0x35c];
    unsigned short cpu;             // 0x35c
    char field_35e[6];
    unsigned char field_364;        // 0x364
};

// A sparse bit vector.
#pragma pack(push, 4)
struct tagSBV {
    unsigned long firstBit;
    unsigned __int64 bits;
    tagSBV *next;
};
#pragma pack(pop)
struct tagBV {
    tagSBV *head;
};
extern const unsigned __int64 BIT_masks[];

enum { REG_EBP = 6, REG_FLAGS = 0x161 };

class ValidateNoWorkerWrite {};
template<class T, class V> class AccessControlled {
    T value;
public:
    __forceinline operator T() const { return value; }
};
extern AccessControlled<int, ValidateNoWorkerWrite> FWvmSafe;
extern const char Opcode_oprnum[];
extern const __int64 Opcode_dope[];
extern TupleType g_103fa638, g_103fa63c, g_103fa64c, g_103fa650, g_103fa654, g_103fa658;
extern const TupleType g_103e8184, g_103e8188, g_103e818c;
extern const TupleType g_103e7368, g_103e736c, g_103e7370;

extern __declspec(thread) int tls_dcb0;             // the line in the source file
extern __declspec(thread) int tls_dcbc;             // the line in the function
extern __declspec(thread) tagSYM *tls_113f4;        // the machine's registers
extern __declspec(thread) int tls_dcf4;
extern __declspec(thread) int tls_dd08;
extern __declspec(thread) int tls_ec38;
extern __declspec(thread) tagMOD *tls_850;

unsigned char SbvTestBit(tagBV *bv, unsigned long bit);
unsigned long MapOpcode(unsigned long opcode);
void LoFinalXorRegReg(Tuple *t, int setCC);
int LoFinalLEAtoMOV(Tuple *t);
int LoFinalAddSubToIncDecWithLiveCCIsOk(Tuple *t, tagSYM *sym);
int LfTryAnd0ToXorPeep(Tuple *t);
void TrySignBitTestPeep(Tuple *t);
void MscVolatileCleanup(tagFUNC *func);
tagSYM *MscGetCorrespondingXMMRegister(tagSYM *reg, int);
int MdmRegsEqual(tagSYM *a, tagSYM *b);
Tuple *PpExtraCompare(Tuple *t, tagSYM **live, int, int, int *changed);
tagSYM *RegGetSubRegIfCan(tagSYM *reg, int bits, int);
Tuple *SzoRetypeLeaf(Tuple *leaf, TupleType type, int);
void CCSetUse(Tuple *t);
tagSYMBOL *newlabel();
extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)
__declspec(noreturn) void assert(const unsigned short *file, int line);

#define CHECKED_AGAIN(type, field) \
    template<class T> static __forceinline type Read_##field(T *p) { __assume(p != 0); return p->field; }
#define VOL_AGAIN(type, field) \
    template<class T> static __forceinline type Read_##field(T *p) { return *(type volatile *)&p->field; }
typedef Tuple *TuplePointer;
typedef tagSYM *SymPointer;
typedef tagSYMBOL *SymbolPointer;
CHECKED_AGAIN(unsigned short, line)
CHECKED_AGAIN(TuplePointer, next)
CHECKED_AGAIN(TuplePointer, constant)
VOL_AGAIN(SymPointer, sym)
VOL_AGAIN(SymPointer, reg)
VOL_AGAIN(TuplePointer, src)
VOL_AGAIN(TuplePointer, dst)
CHECKED_AGAIN(SymbolPointer, symbol)
VOL_AGAIN(unsigned long, opcode)
CHECKED_AGAIN(unsigned long, number)
CHECKED_AGAIN(unsigned char, kind)
CHECKED_AGAIN(__int64, value)

// The same with an assertion, which leaves the read in the compare that uses it.
template<class T> static __forceinline tagSYM *RegOf(T *leaf)
{
    __assume(leaf != 0);
    return leaf->reg;
}
template<class T> static __forceinline const __int64 &ValueOf(T *leaf)
{
    __assume(leaf != 0);
    return leaf->value;
}
template<class T> static __forceinline Tuple *BaseOf(T *leaf)
{
    __assume(leaf != 0);
    return leaf->src;
}
template<class T> static __forceinline Tuple *IndexOf(T *leaf)
{
    __assume(leaf != 0);
    return leaf->dst;
}

static __forceinline bool IsValue(const __int64 &value, unsigned long low)
{
    const unsigned long *half = (const unsigned long *)&value;
    return half[0] == low && half[1] == 0;
}

template<class T> static __forceinline Tuple *NextAgain(T *leaf) { return *(Tuple *volatile *)&leaf->next; }

// The kind goes through a register before it is tested: the assertion stands after the read.
static __forceinline unsigned char KindOf(Tuple *leaf)
{
    unsigned char kind = leaf->kind;
    __assume(leaf != 0);
    return kind;
}

static __forceinline tagSYM *FlagsReg()
{
    return &tls_113f4[REG_FLAGS];
}

// Conditions that many places share. Macros, because each place has its own odds.
// FWvmSafe is read from memory at every test.
#define MayRewrite() (tls_dcf4 && !*(int volatile *)&FWvmSafe)
#define IsReg(leaf) (Read_kind(leaf) == KIND_REG)
#define IsNextReg(leaf) (KindOf(NextAgain(leaf)) == KIND_REG)
#define IsNextConst(leaf) (KindOf(NextAgain(leaf)) == KIND_CONST)

static __forceinline unsigned char Has364()
{
    unsigned char has = tls_850->field_364;
    __assume(tls_850 != 0);
    return has;
}

// Tests of the kind against a set.
static __forceinline int KindMask(Tuple *leaf, int kinds)
{
    unsigned char kind = leaf->kind;
    int mask = (1 << kind) & kinds;
    return mask;
}
#define SymMask(leaf) KindMask(leaf, 6)
#define OperandMask(leaf) KindMask(leaf, 0x7e)
#define ConstMask(leaf) KindMask(leaf, 0x180)
#define MemSymMask(leaf) KindMask(leaf, 0x18)

#define IsVolatileLeaf(leaf) (OperandMask(leaf) && (leaf)->isVolatile)
#define IsVolatileNext(leaf) (OperandMask(Read_next(leaf)) && Read_next(leaf)->isVolatile)

// Whether something reads what the leaf writes.
#define IsUsed(leaf) ((leaf) && SymMask(leaf) && (leaf)->sym->uses)

#define Overlaps(a, b) \
    ((a) == (b) || ((a)->offset < (b)->offset + (b)->size && (b)->offset < (a)->offset + (a)->size))

// Tuple::FindSrcRegInterf, Tuple::FindDstRegInterf and SbvTestBit as the link inlined them here.
static __forceinline Tuple *FindSrcRegInterf(Tuple *p, tagSYM *sym)
{
    tagSYM *base = sym->base;
    while (p) {
        if (p->kind == KIND_REG && p->reg && p->reg->base == base && Overlaps(p->reg, sym))
            return p;
        if (p->kind == KIND_REGSET && SbvTestBit(p->regs, base->number))
            return p;
        p = p->next;
    }
    return p;
}

// The body belongs to another file. The link saw it, and it lets the compiler keep loads across a call. It is not
// inlined in FindSrcRegInterf, but it is in FindDstRegInterf (TestBit).
__declspec(noinline) unsigned char SbvTestBit(tagBV *bv, unsigned long bit)
{
    unsigned long first = bit & ~63;
    tagSBV *node;
    for (node = bv->head; node; node = node->next) {
        if (node->firstBit >= first)
            break;
    }
    if (!node || node->firstBit != first)
        return false;
    return (node->bits & BIT_masks[bit & 63]) != 0;
}

static __forceinline bool TestBit(tagBV *bv, unsigned long bit)
{
    unsigned long first = bit & ~63;
    tagSBV *node;
    for (node = bv->head; node; node = node->next) {
        if (node->firstBit >= first)
            break;
    }
    if (!node || node->firstBit != first)
        return false;
    return (node->bits & BIT_masks[bit & 63]) != 0;
}

static __forceinline Tuple *FindDstRegInterf(Tuple *t, tagSYM *sym)
{
    tagSYM *base = sym->base;
    Tuple *p = t->dst;
    while (p) {
        if (p->kind == KIND_REG) {
            tagSYM *reg = p->reg;
            if (reg && reg->base == base && Overlaps(reg, sym))
                return p;
        } else if (p->kind == KIND_REGSET && TestBit(p->regs, base->number)) {
            return p;
        }
        p = p->next;
    }
    return p;
}

// The constant after the first source. A function, so that the source is read only when the argument is made.
static __forceinline __int64 ConstOf(Tuple *t, Tuple *&src)
{
    src = t->src;
    return src->next->value;
}

static __forceinline void CopyVolatile(Tuple *to, Tuple *from)
{
    unsigned isVolatile = from->isVolatile;
    __assume(from != 0);
    to->isVolatile = isVolatile;
}

static __forceinline unsigned char Cc(Tuple *leaf)
{
    unsigned char cc = leaf->field_3c;
    __assume(leaf != 0);
    return cc;
}

// [reg*1] without a symbol takes more bytes than [reg+reg*1].
static __forceinline void RewriteOpscale(Tuple *t, Tuple *leaf)
{
    if (Read_opcode(leaf) == 0x501 && leaf->scale == 1 && !leaf->indirectSym) {
        Tuple *made;
        if (leaf->kind == KIND_EA)
            made = Tuple::MakeEa(0x4ff, leaf->type, 0, leaf->offset, leaf->dst, leaf->dst);
        else
            made = Tuple::MakeIndir(0x4ff, leaf->type, 0, leaf->offset, leaf->dst, leaf->dst, (unsigned)leaf->reg,
                                    Cc(leaf));
        CopyVolatile(made, leaf);
        Tuple::ReplaceSrc(t, leaf, made);
    }
}

// ebp as the base needs an offset byte: make it the index.
enum Operand { FIRST_SRC, SECOND_SRC, DST };
template<Operand which> static __forceinline void RewriteEbpBase(Tuple *t, Tuple *leaf)
{
    if (Read_opcode(leaf) == 0x4ff && BaseOf(leaf)->reg == &tls_113f4[REG_EBP] && !leaf->scale) {
        Tuple *made;
        tagSYM *sym = leaf->indirectSym;
        if (leaf->kind == KIND_EA)
            made = Tuple::MakeEa(0x4ff, leaf->type, sym, leaf->offset, leaf->dst, leaf->src);
        else
            made = Tuple::MakeIndir(0x4ff, leaf->type, sym, leaf->offset, leaf->dst, leaf->src,
                                    (unsigned)leaf->reg, Cc(leaf));
        CopyVolatile(made, leaf);
        if (which == DST)
            Tuple::ReplaceDst(t, leaf, made);
        else
            Tuple::ReplaceSrc(t, leaf, made);
    }
}

#define HoldsZero(leaf) \
    ((leaf)->sym->storage == 0xd && KindOf(Read_constant((leaf)->sym)) == KIND_CONST && \
     !Read_constant((leaf)->sym)->value)

static __forceinline Tuple *RemoveSelf(Tuple *t)
{
    t = t->prev;
    Tuple::Remove(t->next, 0);
    return t;
}

// The same as RemoveSelf, with Tuple::Remove inlined.
static __forceinline Tuple *UnlinkSelf(Tuple *t)
{
    t = t->prev;
    Tuple *dead = t->next;
    dead->prev->next = dead->next;
    dead->next->prev = dead->prev;
    Tuple::Free(dead);
    return t;
}

#define IsOneOf(type, a, b, c) \
    (TupleType::EquivType(type, a) || TupleType::EquivType(type, b) || TupleType::EquivType(type, c))

static __forceinline void MakeThreeOperands(Tuple *t)
{
    Tuple *rest = Tuple::Copy(t->dst, MEMPOOL_DEFAULT);
    t->src = rest;
    rest->next = Tuple::Copy(t->dst, MEMPOOL_DEFAULT);
}

static __forceinline bool IsWide(const TupleType &type)
{
    if (IsOneOf(type, g_103e7370, g_103e736c, g_103e7368))
        return true;
    if (type.BaseType() == 0xc && type.Size() <= 0x10)
        return true;
    if (type.BaseType() == 0xd && type.Size() <= 0x10)
        return true;
    if (type.BaseType() == 0xe && type.Size() <= 0x10)
        return true;
    return false;
}

#define IsXmmNumber(leaf) (Read_number((leaf)->reg) >= 0x90 && Read_number((leaf)->reg) <= 0x15f)
#define IsXmmReg(sym) \
    (((tagSYM const volatile *)(sym))->number >= 0x90 && ((tagSYM const volatile *)(sym))->number <= 0x15f)

// A move between registers without a type that needs more: with the whole xmm registers it is shorter.
static __forceinline void UseXmm(Tuple *t, Tuple *dst, Tuple *src)
{
    if (IsWide(dst->type) || IsWide(src->type))
        return;
    t->opcode = MapOpcode(0x13d);
    src->type = g_103fa658;
    dst->type = g_103fa658;
    src->reg = MscGetCorrespondingXMMRegister(src->reg, 0);
    dst->reg = MscGetCorrespondingXMMRegister(dst->reg, 0);
    src->sym = src->reg;
    dst->sym = dst->reg;
}

// x & 0xff, x & 0xffff and x & 0xffffffff are moves with zero extension, when nothing reads the flags.
static __forceinline bool AndToMove(Tuple *t, Tuple *src)
{
    Tuple *flags = Tuple::FindDstRegInterf(t, FlagsReg());
    if (SymMask(flags) && flags->sym->uses)
        return false;
    unsigned type;                  // the bits of a TupleType
    unsigned long opcode;
    Tuple *mask = Read_next(src);
    if (IsValue(ValueOf(mask), 0xff)) {
        type = g_103fa64c.bits;
        opcode = 0x160;
    } else if (IsValue(ValueOf(mask), 0xffff)) {
        type = g_103fa650.bits;
        opcode = 0x162;
    } else if (IsValue(ValueOf(mask), 0xffffffff)) {
        type = g_103fa654.bits;
        opcode = 0x161;
    } else {
        return false;
    }
    if (!((unsigned short)(t->type.bits ^ type) & 0xfff))
        opcode = 0x13b;
    tagSYM *part = RegGetSubRegIfCan(t->src->reg, (type & 0xfff) * 8, 0);
    if (!part)
        return false;
    Tuple::RemoveDst(t, flags);
    Tuple::RemoveSrc(t, t->src->next);
    t->src->reg = part;
    Tuple::ChangeLeafType(t->src, TupleType(type));
    t->opcode = MapOpcode(opcode);
    return true;
}

// An instruction whose second operand does nothing: x + 0, x & -1, x | 0.
static __forceinline void LoFinalNoopInst(Tuple *t, tagSYM **live)
{
    unsigned opcode = t->opcode;
    if (!opcode || opcode >= 0x4f5 || Opcode_oprnum[opcode] != 2 || !(Opcode_dope[opcode] & 0x40))
        return;
    Tuple *src = t->src;
    if (!IsNextConst(src))
        return;
    int neutral;
    if (opcode == 3 || opcode == 0x29e)
        neutral = 0;
    else if (opcode == 0xa)
        neutral = -1;
    else if (opcode == 0x16d)
        neutral = 0;
    else
        return;
    Tuple *constant = src->next;
    __int64 same = Tuple::FixIval(neutral, constant->type);
    __int64 value = *(__int64 volatile *)&constant->value;
    if (value == same) {
        if (!*live) {
            Tuple::Remove(t, 0);
            return;
        }
    } else {
        __int64 volatile kept = value;  // the original stores the constant in the frame; nothing reads it
    }
}

// @ 0x100b00b0 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,126,17,18,19,20,22,23,24,25,29,30,31,32,33,34,35,36,38,39,28,40,41,42,51,43,44,45,46,47,48~,26,27,53,54,55,56,57,58,59,60,61,62,63,64,65,170,171,172,173,118,119,251,252,339,340,355,356,357,86,87,123,124,125~,66,373,67,68,69,70,195,196,37~,73,74,75,106,107,108,109,110,52,71,72,100,164,101,102,103,104,105,88,89,90,91,92,93,94,95,96,97,98,99,168,169,197,198,79,80,81,82,83,84,85,113,114,115,116,117,76,77,78,166,167,111,112,147,148,149,150,151,152,153,154,210,163,165,206,207,208,127,128,412,142,143,144,145,146,199,188,189,190,191,192,21,240,241,336,354,338,250,120,121,217,186,187,49,50,174,175,176,177,178,155,156,157,158,159,160,161,162,281,282,283,284,285,286,303,304,305,346,215,216,341,342,358,359,360,193,194,258,259,260,122,200,201,202,203,218,219,220,221,222,223,224,225,242,226,243,244,179,180,181,182,183,184,185~,366,367,361,229,230,231,232,233,234,235,257,129,130,131,132,133,134,397,135,136,137,138,139,140,403,141,204,205,269,270,271,272,212,213,214,211,287,288,289,290,291,292,293,209,227,228,263,264,265,266,267,268,306,348,349,307,350,351,308,309,310,311,328,261,329,330,365,246,247,248,262,278,279,280,236,237,238,239,352,353,301,302,253,254,255,256,294,295,296,297,298,299,300,331,312,314,273,274,275,276,324,325,343,333,334,335,337,332,277,327,345,245,344,316,317,318,362,364,319,326,249/368,369,370,371,372,374,375,376,347,391,381,315,380,387,388,389,390,323,382,383,384,385,386,320,321,322,363,377,378,379,392,393,394,395,396,398,399,400,401,402,313,404,405,406,407,408,409,410,411,413,414,415,416,417,418,419,420,421,422,423,424,425,426,427,428,429,430,431,432,433; lines docs/forced/100b00b0.txt
void LoFinalLower(tagFUNC *func)
{
    Tuple *end = func->body->last->end;
    Tuple *t = func->body->first->first->next;
    tagSYM *live = 0;               // the flags the instruction sets, when something reads them
    Tuple *label = 0;
    Tuple *a, *b, *next;
    for (; t != end; t = next) {
        next = t->next;
        if (!t->isInstr)
            continue;
        tls_dcbc = Read_line(t);
        if (Read_line(t))
            tls_dcb0 = Read_line(t) + func->baseLine;
        Tuple *srcs = t->src;
        Tuple *flags = FindSrcRegInterf(t->src, FlagsReg());
        if (IsUsed(flags)) {
            live = 0;
            _ReadWriteBarrier();    // keeps the branch: without it c2 makes neg/sbb/and of it
        }
        flags = FindDstRegInterf(t, FlagsReg());
        if (IsUsed(flags))
            live = flags->sym;
        if (srcs) {
            RewriteOpscale(t, srcs);
            RewriteEbpBase<FIRST_SRC>(t, t->src);
            if (Read_next(t->src))
                RewriteEbpBase<SECOND_SRC>(t, Read_next(t->src));
        }
        if (t->dst)
            RewriteEbpBase<DST>(t, t->dst);

        unsigned long opcode = t->opcode;
        switch (t->opcode) {
        case 0x13b: {
            Tuple *src = t->src;
            tagSYM *sym;
            if (MemSymMask(src)) {
                if (!(src->kind == 3 && (sym = Read_sym(src), Read_symbol(sym)) &&
                      (*(SymbolPointer volatile *)&sym->symbol)->field_34 == 1 &&
                      (Read_symbol(Read_sym(src))->flags & 0x1000))) {
                    t->opcode = MapOpcode(0x114);
                    continue;
                }
            }
            if (!IsReg(t->dst))
                break;
            if (!live) {
                if (opcode == 0x13b) {
                    a = t->dst;
                    b = src;
                }
                if (ConstMask(src)) {
                    if (!src->value) {
                        LoFinalXorRegReg(t, 1);
                        break;
                    }
                } else if (KindOf(a) == KIND_REG && IsReg(b) &&
                           HoldsZero(b) && a->reg != b->reg) {
                    Tuple::Free(b);
                    LoFinalXorRegReg(t, 1);
                    break;
                }
            }
            if (IsReg(src) && t->dst->reg == src->reg)
                t = UnlinkSelf(t);
            break;
        }
        case 0x32: {
            int changed;
            next = PpExtraCompare(t, &live, 0, 0, &changed);
            if (changed)
                continue;
            if (Read_opcode(t) == 0x32) {
                a = t->src;
                if (IsReg(a) && HoldsZero(a)) {
                    b = a;                          // the zero counts as the second operand
                    Tuple *&second = a->next;       // the reference keeps this load a value of its own
                    a = second;
                } else {
                    b = a->next;
                }
            }
            Tuple *src = t->src;
            if (IsReg(src) && IsNextConst(src) && !Read_next(src)->value) {
                t->opcode = MapOpcode(0x2a4);
                Tuple *zero = src->next;
                Tuple::ReplaceAndUnlinkSrc(t, zero, t->src);
                Tuple::Free(zero);
            }
            break;
        }
        case 0x10a: {
            Tuple *rest = t->src;
            t->opcode = MapOpcode(0x21b);
            MakeThreeOperands(t);
            t->src->next->next = rest;
            if (!rest)
                Tuple::AppendDst(t, Tuple::MakePhysReg(REG_FLAGS, g_103fa63c));
            break;
        }
        case 0x10b: {
            Tuple *rest = t->src->next;
            t->opcode = MapOpcode(2);
            MakeThreeOperands(t);
            t->src->next->next = rest;
            break;
        }
        case 0x10c:
            Tuple::Remove(t, 0);
            continue;
        case 0x10f:
            Tuple::InsertSrc1(t, Tuple::UseLeaf(t->dst));
            Tuple::InsertSrc2(t, Tuple::UseLeaf(t->dst));
            if (IsOneOf(t->type, g_103e8184, g_103e8188, g_103e818c))
                t->opcode = MapOpcode(0x364);
            else
                t->opcode = MapOpcode(0x1ac);
            break;
        case 0x110:
            LoFinalXorRegReg(t, 0);
            break;
        case 0x111:
            MakeThreeOperands(t);
            if (IsOneOf(t->type, g_103e8184, g_103e8188, g_103e818c))
                t->opcode = MapOpcode(0x3e9);
            else
                t->opcode = MapOpcode(0x1ff);
            break;
        case 0x112:
            MakeThreeOperands(t);
            if (IsOneOf(t->type, g_103e8184, g_103e8188, g_103e818c))
                t->opcode = MapOpcode(0x3e8);
            else
                t->opcode = MapOpcode(0x2b6);
            break;
        case 0x113:
            MakeThreeOperands(t);
            if (IsOneOf(t->type, g_103e8184, g_103e8188, g_103e818c))
                t->opcode = MapOpcode(0x3e9);
            else
                t->opcode = MapOpcode(0x2b7);
            break;
        case 0x114: {
            // An address: a shorter instruction when it does the same.
            if (t->src->kind != KIND_EA || t->src->indirectSym)
                break;
            if (LoFinalLEAtoMOV(t))
                continue;
            if (live)
                break;
            Tuple *src = t->src;
            if (Read_opcode(src) == 0x4fe && src->src->reg == t->dst->reg) {
                long offset = src->offset;
                Tuple::ReplaceSrc(t, src, t->dst);
                if (offset == 1) {
                    t->opcode = MapOpcode(0xf7);
                } else if (offset == -1) {
                    t->opcode = MapOpcode(0x75);
                } else {
                    t->opcode = MapOpcode(3);
                    Tuple::AppendSrc(t, Tuple::MakeIntConst(t->type, offset));
                }
            } else {
                if (MayRewrite() && Read_opcode(src) == 0x4ff && Read_opcode(next) == 3) {
                    Tuple *sum = next->src;
                    if (IsReg(sum) && IsNextReg(sum) && RegOf(Read_next(sum)) == RegOf(t->dst) &&
                        RegOf(src->src) == RegOf(src->dst) && !src->scale && RegOf(t->dst) != RegOf(next->dst)) {
                        if (flags = Tuple::FindDstRegInterf(next, FlagsReg()), !IsUsed(flags)) {
                            Tuple *address = Tuple::MakeEa(0x4ff, t->src->type, 0, t->src->offset, sum, t->src->dst);
                            CopyVolatile(address, t->src);
                            address->scale = 1;
                            Tuple *made = Tuple::MakeUnary(0x114, next->type, next->dst, address, Tuple::InsertBefore,
                                                           t);
                            Tuple::Remove(next, 0);
                            next = made;
                            break;
                        }
                        src = t->src;
                    }
                }
                if (Read_opcode(src) == 0x4ff && !src->offset && !src->scale) {
                    tagSYM *other;
                    Tuple *to;
                    if (RegOf(src->src) == RegOf(t->dst))
                        other = src->dst->reg;
                    else if (to = t->dst, RegOf(src->dst) == RegOf(to))
                        other = src->src->reg;
                    else {
                        if (next && Read_opcode(next) == 0x29e && IsNextReg(next->src) &&
                            Tuple::AreSameFinalLeaf(to, next->dst) &&
                            (flags = Tuple::FindDstRegInterf(next, FlagsReg()), !IsUsed(flags))) {
                            Tuple *left;
                            if (RegOf(t->src->src) == RegOf(Read_next(next->src)))
                                left = t->src->dst;
                            else if (RegOf(t->src->dst) == RegOf(Read_next(next->src)))
                                left = Read_src(t->src);
                            else
                                break;
                            int number = left->reg->number;
                            t->opcode = MapOpcode(0x13b);
                            Tuple::ReplaceSrc(t, t->src, Tuple::MakePhysReg(number, g_103fa638));
                            SzoRetypeLeaf(t->src, t->type, 0);
                            Tuple::Remove(next, 0);
                            next = t;
                        }
                        break;
                    }
                    int number = other->number;
                    Tuple::ReplaceSrc(t, src, t->dst);
                    t->opcode = MapOpcode(3);
                    Tuple::AppendSrc(t, Tuple::MakePhysReg(number, g_103fa638));
                    SzoRetypeLeaf(t->src->next, t->type, 0);
                    next = t;
                } else if (Read_opcode(src) == 0x501 && src->scale > 1 && !src->offset &&
                           !(MayRewrite() && tls_dd08)) {
                    Tuple *index = Read_dst(src);
                    int scale = ((Tuple const volatile *)src)->scale;
                    Tuple *to = t->dst;
                    if (RegOf(index) != to->reg)
                        Tuple::MakeUnary(0x13b, t->type, to, src->dst, Tuple::InsertBefore, t);
                    Tuple::ReplaceSrc(t, t->src, t->dst);
                    t->opcode = MapOpcode(0x288);
                    Tuple::AppendSrc(t, Tuple::MakeIntConst(t->type, scale));
                } else {
                    break;
                }
            }
            CCSetUse(t);
            break;
        }
        case 3:
        case 0x11f:
        case 0x29e: {
            tagSYM *flag = *(tagSYM *volatile *)&live;
            if (flag) {
                if (!IsNextConst(t->src) || !LoFinalAddSubToIncDecWithLiveCCIsOk(t, flag))
                    break;
            } else {
                if (next && Read_opcode(next) == (opcode == 3 ? 0x29e : 3) &&
                    Tuple::AreSameFinalLeaf(t->dst, next->dst) &&
                    !IsVolatileLeaf(t->dst) && !IsVolatileLeaf(next->dst) &&
                    Tuple::AreSameFinalLeaf(t->src->next, next->src->next) &&
                    !IsVolatileNext(t->src) && !IsVolatileNext(next->src) &&
                    (flags = Tuple::FindDstRegInterf(next, FlagsReg()), !IsUsed(flags))) {
                    Tuple *prev = t->prev;
                    Tuple::Remove(t, 0);
                    Tuple::Remove(next, 0);
                    next = prev->next;
                    continue;
                }
                if (!IsNextConst(t->src))
                    break;
            }
            __int64 value = Read_next(t->src)->value;
            if (value != 1 && value != -1)
                break;
            Tuple::RemoveSrc(t, t->src->next);
            if (t->opcode == 3) {
                if (value == 1)
                    t->opcode = MapOpcode(0xf7);
                else
                    t->opcode = MapOpcode(0x75);
            } else if (t->opcode == 0x11f) {
                if (value == 1)
                    t->opcode = MapOpcode(0x123);
                else
                    t->opcode = MapOpcode(0x124);
            } else {
                if (value == 1)
                    t->opcode = MapOpcode(0x75);
                else
                    t->opcode = MapOpcode(0xf7);
            }
            break;
        }
        case 0xa: {
            Tuple *src;
            if (MayRewrite() && (src = t->src, IsReg(src)) && IsNextConst(src)) {
                if (AndToMove(t, src))
                    break;
                if (t->type.Size() == 8 &&
                    Tuple::FixIval(ConstOf(t, src), g_103fa654) == src->next->value) {
                    // The upper half of the constant is only its sign: 32 bits do.
                    TupleType half((TyBaseType)t->type.BaseType(), 4, TY_ALIGN_DEFAULT);
                    SzoRetypeLeaf(t->dst, half, 0);
                    SzoRetypeLeaf(t->src, half, 0);
                    SzoRetypeLeaf(t->src->next, half, 0);
                    t->type = half;
                    break;
                }
            }
        }
            // fall through
        case 0x16d:
            if (MayRewrite()) {
                Tuple *mine, *its;
                if (Read_opcode(next) == t->opcode && (mine = t->src, IsNextConst(mine)) &&
                    (its = next->src, IsNextConst(its)) && Tuple::AreSameFinalLeaf(mine, its)) {
                    __int64 value = next->src->next->value;
                    if (Read_opcode(t) == 0x16d)
                        value |= t->src->next->value;
                    else
                        value &= t->src->next->value;
                    value = Tuple::FixIval(value, next->type);
                    next->src->next->value = value;
                    Tuple::Remove(t, 0);
                    continue;
                }
                if (Read_opcode(t) == 0xa && LfTryAnd0ToXorPeep(t))
                    continue;
            }
            // fall through
        case 0x2a4:
            if (Read_opcode(t) == 0x2a4)
                TrySignBitTestPeep(t);
            break;
        case 0x18:                  // the original tests for it, but what it did left no code
            flags = 0;
            break;
        case 0x159:
        {
            Tuple *dst = t->dst;
            if (IsReg(dst)) {
                Tuple *src = t->src;
                if (IsReg(src))
                    UseXmm(t, dst, src);
            }
        }
            // fall through
        case 0x13c: case 0x13d: case 0x142: case 0x154: case 0x326: case 0x327: case 0x32a:
            if (IsReg(t->dst) && IsReg(t->src) && MdmRegsEqual(t->dst->reg, t->src->reg))
                t = RemoveSelf(t);
            break;
        case 0x215:
        case 0x216:
            if (tls_850->cpu == 2 && Has364() && !live && IsReg(t->src) &&
                t->src->type.Size() >= 2 && IsNextConst(t->src)) {
                t->opcode = MapOpcode(opcode == 0x215 ? 0x289 : 0x28b);
                Tuple::InsertSrc1(t, Tuple::Copy(t->src, MEMPOOL_DEFAULT));
            }
            break;
        case 0x288:
            if (MayRewrite() && IsReg(t->src) &&
                ConstMask(Read_next(t->src)) && IsValue(ValueOf(Read_next(t->src)), 1)) {
                Tuple *src = t->src;
                t->opcode = MapOpcode(3);
                Tuple::ReplaceSrc(t, src->next, src);
            }
            break;
        case 0x33e:
        case 0x342: {
            tagSYM *from;
            Tuple *to = t->dst;
            if (IsReg(to) && IsXmmNumber(to) &&
                IsReg(t->src) && (from = t->src->reg, IsXmmReg(from)) &&
                MdmRegsEqual(Read_reg(to), from))
                t = RemoveSelf(t);
            break;
        }
        case 0x33f:
        case 0x343: {
            Tuple *src = t->src;
            if (NextAgain(src) && !(KindOf(NextAgain(src)) == KIND_REG &&
                                    NextAgain(src)->reg->number >= 0x90 && NextAgain(src)->reg->number <= 0x15f))
                assert((const unsigned short *)L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\amd64\\finlower.c", 0x314);
            if (MdmRegsEqual(t->dst->reg, src->reg) && MdmRegsEqual(src->reg, NextAgain(src)->reg))
                t = RemoveSelf(t);
            break;
        }
        case 0x54e:
            if (MayRewrite() || (func->flags_e4 & 0xa00000)) {
                if (!label)
                    label = Tuple::MakeLabel(newlabel());
                Tuple::ReplaceBranchTarget(t, label, 0);
            } else {
                Tuple::Remove(t, 0);
            }
            continue;
        case 0x577:
            continue;
        }
        LoFinalNoopInst(t, &live);
    }
    if (label)
        Tuple::InsertBefore(Tuple::FindPrev(func->body->last->end, KIND_BLOCK_END), label);
    if (tls_ec38)
        MscVolatileCleanup(func);
}
