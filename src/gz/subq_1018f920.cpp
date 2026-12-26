// @ 0x1018f920 forced 0,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,27,28,29,42,60,63,64,65,66,46,47,30,48,49,50,51,52,58,59,23,24,25,26,2,43,44,87,88,96,75,76,77,78,79,80,81,82,101,102,103,104,105,107,108,19,20,21,33,34,39,35,36,22,37,38,53,54,55,70,71~,56,68,69,57,61,84,91,85,86,62,40,41,83,114,116,117,118,119,120,122,123,124,125,126,127,128,129,130,131,132,97,74~,121/31,32,45,89,90,98,109,110,111,133,112,113,115,92,99,100,93,94,95,72,73,106,67,134,135,136; speed off; counts entry=1000 L112#1=1/0 fill; reg t1220 edi
// build: ltcg
// build: /GS
// gz.obj: insert the /RTCu runtime checks into a function: a flag per tracked local,
// cleared at its scope pragma, set before every definition and tested before every use
// that no definition reaches.
#include <malloc.h>
#include "accessors.h"

struct tagSYMBOL;
struct tagBLOCK;
struct tagBV;
enum tagMEMPOOL { MEMPOOL_0 = 0, MEMPOOL_8 = 8 };

class TupleType {
public:
    unsigned bits;
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    static bool EquivType(const TupleType &a, const TupleType &b);
    __forceinline unsigned BaseType() const { return (bits >> 12) & 0x1f; }
};

class Tuple {
public:
    void *vtable;                                   // 0x00
    Tuple *next;                                    // 0x04
    int opcode;                                     // 0x08
    unsigned char kind;                             // 0x0c
    unsigned char flags;                            // 0x0d
    unsigned char field_e;                          // 0x0e
    unsigned char condition;                        // 0x0f
    TupleType type;                                 // 0x10
    int field_14;                                   // 0x14
    Tuple *prev;                                    // 0x18
    unsigned field_1c;                              // 0x1c
    unsigned short line;                            // 0x20
    unsigned short field_22;                        // 0x22
    union { int field_24; struct tagSYM *sym; };    // 0x24
    struct SCOPELOCAL *locals;                      // 0x28
    int field_2c;                                   // 0x2c
    Tuple *src;                                     // 0x30
    Tuple *dst;                                     // 0x34
    int field_38;                                   // 0x38
    Tuple *field_3c;                                // 0x3c
    unsigned char get_kind();
    unsigned long get_opcode();
    static void InsertBefore(Tuple *, Tuple *);
    static void InsertAfter(Tuple *, Tuple *);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *,
                            void (__fastcall *)(Tuple *, Tuple *), Tuple *);
    static Tuple *MakeUserVar(tagSYMBOL *);
    static Tuple *FindDstSym(Tuple *, struct tagSYM *);
};

struct tagSYM {
    TupleType type;                                 // 0x00
    tagSYMBOL *symbol;                              // 0x04
    unsigned char kind;                             // 0x08
    unsigned char field_9;
    unsigned char field_a;
    unsigned char field_b;
    tagSYM *base;                                   // 0x0c
    tagSYM *equivNext;                              // 0x10
    int field_14;                                   // 0x14
    Tuple *def;                                     // 0x18
    int field_1c;                                   // 0x1c
    unsigned key;                                   // 0x20
    int size;                                       // 0x24
    int offset;                                     // 0x28
};

struct tagFUNC {
    tagSYMBOL *symbol;                              // 0x00
    char field_4[4];
    struct tagFLOWGRAPH *graph;                      // 0x08
    char field_c[0x3c];
    int baseLine;                                   // 0x48
};
struct tagFLOWGRAPH {
    tagBLOCK *first;
    tagBLOCK *last;
};
struct tagBLOCK {
    char field_0[0x1c];
    Tuple *marker;                                  // 0x1c
    Tuple *last;                                    // 0x20
};

struct SCOPELOCAL {
    SCOPELOCAL *next;                               // 0x00
    tagSYMBOL *symbol;                              // 0x04
};

struct RTCUNINIT {
    tagSYM *sym;                                    // 0x00
    unsigned idx;                                   // 0x04
    RTCUNINIT *next;                                // 0x08
};

// The thread's state; members are named after their offsets in it. The link of this file puts the variable at 0xf0.
struct TlsBlock {
    char field_0[0xdcb0 - 0xf0];
    int lineNumber;                                 // 0xdcb0
    char field_dcb4[8];
    int lineOffset;                                 // 0xdcbc
    char field_dcc0[0xe0b4 - 0xdcc0];
    RTCUNINIT *rtcSymList;                          // 0xe0b4
    unsigned rtcCount;                              // 0xe0b8
    unsigned rtcMaxKey;                             // 0xe0bc
    Tuple **rtcFlags;                               // 0xe0c0
};

extern __declspec(thread) TlsBlock tls_100;
extern TupleType g_103e79c4, g_103e79c8;

extern tagBV *FbvCreate(tagMEMPOOL, unsigned long);
extern void FbvSetBit(tagBV *, unsigned long);
extern unsigned char FbvTestBit(tagBV *, unsigned long);
extern void BvFreePbv(tagBV *);
extern char *getmem(unsigned, unsigned);
extern tagSYMBOL *newname(unsigned, long, unsigned short, tagMEMPOOL, int, unsigned long);
extern tagSYM *SSGetBESym(tagSYMBOL *);
extern void __fastcall RtcUninitUse(Tuple *, int, tagSYM *);
extern void __fastcall RtcUninitDef(Tuple *, int, tagSYM *);

CHECKED_READ(rtcCount)
CHECKED_READ(rtcMaxKey)
CHECKED_READ(line)

// The callees below stand here with their real bodies (each is matched in a file of its own), so that the link sees which
// registers and what memory they leave alone. RtcUninitDef is written a little more simply: src/gz/uninit.cpp reads the
// flag through an accessor.
__declspec(noinline) bool TupleType::EquivType(const TupleType &a, const TupleType &b)
{
    return a.bits == b.bits;
}

__declspec(noinline) unsigned char Tuple::get_kind()
{
    return kind;
}

__declspec(noinline) unsigned long Tuple::get_opcode()
{
    return opcode;
}

__declspec(noinline) Tuple *Tuple::FindDstSym(Tuple *t, tagSYM *sym)
{
    for (Tuple *p = t->dst; p; p = p->next) {
        if (!((1u << p->kind) & 6))
            continue;
        tagSYM *dst = p->sym;
        if (dst->base == sym->base &&
            (dst == sym || (dst->offset < sym->size + sym->offset &&
                            sym->offset < dst->size + dst->offset)))
            return p;
    }
    return 0;
}

struct tagBV {
    char field_0[8];
    unsigned __int64 words[1];
};
extern const unsigned __int64 BIT_masks[64];
__declspec(noinline) unsigned char FbvTestBit(tagBV *bv, unsigned long bit)
{
    if (!(bv->words[bit >> 6] & BIT_masks[bit & 63]))
        return 0;
    return 1;
}

__declspec(noinline) void __fastcall RtcUninitDef(Tuple *t, int idx, tagSYM *)
{
    Tuple::MakeUnary(0x510, g_103e79c4, tls_100.rtcFlags[idx], Tuple::MakeIntConst(g_103e79c4, 1), Tuple::InsertBefore, t);
}

// Invented: a second caller (the original has many). With only one, the link builds g_103e79c8 into EquivType.
int IsFlagType(const TupleType &type)
{
    return TupleType::EquivType(type, g_103e79c4);
}

// The operand kinds that name a symbol.
static __forceinline bool IsSymbolKind(Tuple *t)
{
    int mask = (1 << t->kind) & 6;
    return mask != 0;
}

// The symbol of an operand. The __assume on the field's address (true of any) keeps the read apart from the one above it.
static __forceinline tagSYM *SymbolOf(Tuple *t)
{
    tagSYM *&sym = t->sym;
    __assume(&sym != 0);
    return sym;
}

static __forceinline unsigned short SizeOf(Tuple *t)
{
    return (unsigned short)t->type.bits & 0xfff;
}

// The types that need no check at a use: g_103e79c8, and one byte of base type 6 or 7.
static __forceinline bool IsUncheckedType(Tuple *t)
{
    int same = TupleType::EquivType(t->type, g_103e79c8);
    if (same)
        return true;
    return (t->type.BaseType() == 6 || t->type.BaseType() == 7) && SizeOf(t) == 1;
}

void __fastcall RtcUninitMakeChecks(tagFUNC *f)
{
    int depth = 0;
    if (Read_rtcCount(&tls_100) == 0)
        return;
    tagBV *tracked = FbvCreate(MEMPOOL_8, Read_rtcCount(&tls_100));
    int *indexOf = (int *)_alloca((tls_100.rtcMaxKey + 1) * sizeof(int));
    tls_100.rtcFlags = (Tuple **)getmem(8, Read_rtcCount(&tls_100) * sizeof(Tuple *));
    for (unsigned i = 0; i <= tls_100.rtcMaxKey; i++)
        indexOf[i] = -1;
    for (RTCUNINIT *n = tls_100.rtcSymList; n; n = n->next) {
        FbvSetBit(tracked, n->idx);
        indexOf[n->sym->key] = n->idx;
    }
    for (unsigned i = 0; i < tls_100.rtcCount; i++)
        tls_100.rtcFlags[i] = Tuple::MakeUserVar(newname(2, 1, 1, MEMPOOL_0, 4, 0));

    Tuple *end = f->graph->last->last;
    Tuple *next;
    for (Tuple *cur = f->graph->first->marker->next; cur != end; cur = next) {
        next = cur->next;
        tls_100.lineOffset = Read_line(cur);
        if (Read_line(cur) != 0)
            tls_100.lineNumber = Read_line(cur) + f->baseLine;
        if (cur->kind == 0x16 && cur->opcode == 0x598) {
            // the pragma that opens a scope: clear the flags of its locals
            for (SCOPELOCAL *local = cur->locals; local; local = local->next) {
                for (tagSYM *member = SSGetBESym(local->symbol); member; member = member->equivNext) {
                    if (member->key <= Read_rtcMaxKey(&tls_100)) {
                        int flag = indexOf[member->key];
                        if (flag != -1 && FbvTestBit(tracked, flag))
                            Tuple::MakeUnary(0x510, g_103e79c4, tls_100.rtcFlags[flag],
                                             Tuple::MakeIntConst(g_103e79c4, 0), Tuple::InsertAfter, cur);
                    }
                }
            }
        } else if (cur->flags & 1) {
            Tuple *inner;
            if (cur->kind == 0x15 && cur->opcode == 0x555)
                inner = cur->field_3c;
            else
                inner = cur;
            do {
                if (inner->flags & 1) {
                    Tuple *leaf;
                    for (leaf = inner->src; leaf; leaf = leaf->next) {
                        unsigned char kind = leaf->kind;
                        if (kind == 2) {
                            tagSYM *used = leaf->sym;
                            tagSYM *base = used->base;
                            if (base == used && IsUncheckedType(leaf)) {
                                if (IsSymbolKind(leaf) && used->def)
                                    depth--;
                                continue;
                            } else {
                                if (used->key <= tls_100.rtcMaxKey) {
                                    int index = indexOf[used->key];
                                    if (index != -1 && FbvTestBit(tracked, index)) {
                                        // walk back to the instruction where the value on the stack of
                                        // pending symbol operands was made, looking for a definition on the way
                                        int count = depth;
                                        int found = 0;
                                        Tuple *q;
                                        for (q = inner->src; q; q = q->next) {
                                            if (q == leaf)
                                                break;
                                            if (IsSymbolKind(q) && q->sym->def)
                                                count++;
                                        }
                                        Tuple *p;
                                        for (p = cur->prev; p && count; p = p->prev) {
                                            if (Tuple::FindDstSym(p, base))
                                                found = 1;
                                            if (p->flags & 1) {
                                                for (q = p->src; q; q = q->next)
                                                    if (IsSymbolKind(q) && q->sym->def)
                                                        count++;
                                                for (q = p->dst; q; q = q->next)
                                                    if (IsSymbolKind(q) && q->sym->def)
                                                        count--;
                                            }
                                        }
                                        if (!found)
                                            RtcUninitUse(p->next, index, used);
                                    }
                                }
                            }
                        } else if (kind == 3) {
                            for (tagSYM *part = leaf->sym->base; part; part = part->equivNext) {
                                if (part->key <= tls_100.rtcMaxKey && indexOf[part->key] != -1
                                    && FbvTestBit(tracked, indexOf[part->key]))
                                    RtcUninitDef(cur, indexOf[part->key], part);
                            }
                        }
                        if (IsSymbolKind(leaf) && leaf->sym->def)
                            depth--;
                    }
                    for (leaf = inner->dst; leaf; leaf = leaf->next) {
                        if (((1 << leaf->kind) & 6) && leaf->sym->def)
                            depth++;
                        if (leaf->kind == 2) {
                            tagSYM *defined = SymbolOf(leaf);
                            for (tagSYM *other = defined->base; other; other = other->equivNext) {
                                if (other->key <= tls_100.rtcMaxKey
                                    && (defined == other || (defined->offset < other->size + other->offset
                                                         && other->offset < defined->size + defined->offset))
                                    && indexOf[other->key] != -1 && FbvTestBit(tracked, indexOf[other->key]))
                                    RtcUninitDef(cur, indexOf[other->key], defined);
                            }
                        }
                    }
                }
            } while (cur->get_kind() == 0x15 && cur->get_opcode() == 0x555 && (inner = inner->next) != 0);
        }
    }
    BvFreePbv(tracked);
    tls_100.rtcSymList = 0;
    tls_100.rtcCount = 0;
    tls_100.rtcMaxKey = 0;
}
