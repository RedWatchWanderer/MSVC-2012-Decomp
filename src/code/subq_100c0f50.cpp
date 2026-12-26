// build: /O2 /GS /Zc:wchar_t-
// The encoder of the x64 code generator (code.obj): writes the machine code of one instruction.

class TupleType {
public:
    unsigned bits;                                  // bits 0..11: the size in bytes, 12..16: the base type
    __forceinline unsigned Base() const { return bits >> 12 & 0x1f; }
    __forceinline unsigned short Size() const { return *(const unsigned short *)&bits & 0xfff; }
};

struct tagFUNC;
struct tagMOD {
    char field_0[0x398];
    unsigned char field_398;                        // 0x398
};

struct _IMAGE_RELOCATION;
struct RelocNode {
    unsigned key;
    _IMAGE_RELOCATION *record;
    RelocNode *next;
};

#pragma pack(push, 1)
struct tagSYMBOL {
    char field_0[0xc];
    tagSYMBOL *section;                             // 0x0c
    char field_10[0x14];
    unsigned index;                                 // 0x24
    unsigned key;                                   // 0x28
    char field_2c[8];
    unsigned char kind;                             // 0x34
    char field_35[6];
    unsigned : 15;
    unsigned flag15 : 1;                            // 0x3b, bit 15
    __forceinline int IsFlag15() const { int f = flag15; __assume(f <= 1); return f; }
    char field_3f[15];
    RelocNode *relocs;                              // 0x4e
    char field_52[0x54];
    RelocNode *extraRelocs;                         // 0xa6
};
#pragma pack(pop)

// A register: `number` names it (al is 0x41), `family` is the 64-bit register that it is a part of.
struct tagSYM {
    char field_0[0xc];
    tagSYM *family;                                 // 0x0c
    char field_10[0x10];
    unsigned number;                                // 0x20
    char field_24[8];
    int code;                                       // 0x2c: the register's number in an instruction
    char field_30[0x34];
};

class Tuple {
public:
    void *vtable;
    Tuple *next;                                    // 0x04
    unsigned long opcode;                           // 0x08
    unsigned char kind;                             // 0x0c
    char field_d[2];
    unsigned char condition;                        // 0x0f
    TupleType type;                                 // 0x10
    char field_14[8];
    unsigned operandFlags;                          // 0x1c: bits 10..12: the segment register of a memory operand
    char field_20[4];
    union { tagSYMBOL *symbol; unsigned char padding; };                    // 0x24
    union { tagSYM *reg; int intValue; __int64 longValue; };                // 0x28
    union { Tuple *src; Tuple *base; };             // 0x30
    Tuple *dst;                                     // 0x34
    char field_38[9];
    unsigned char callFlags;                        // 0x41
};

#pragma pack(push, 2)
struct _IMAGE_RELOCATION {
    unsigned address, index;
    unsigned short type;
};
#pragma pack(pop)
struct tagCOFF_RELOC {
    int count, capacity;
    tagCOFF_RELOC *next;
    _IMAGE_RELOCATION records[1];
};
struct DATABUF {
    DATABUF *next;
    unsigned start;                                 // 0x04
    char field_8[8];
    tagCOFF_RELOC *relocs;                          // 0x10
};

struct FixupState {
    unsigned long offset;
    short type;
    unsigned short kind;
    DATABUF *buf;
};

// The compiler's thread state.
struct ThreadState {
    char field_0[0x850];
    tagMOD *mod;                                    // 0x850
    char field_854[0x58f8 - 0x854];
    _IMAGE_RELOCATION *newReloc;                    // 0x58f8
    char field_58fc[0x113f4 - 0x58fc];
    tagSYM *regs;                                   // 0x113f4
    char field_113f8[0x115bc - 0x113f8];
    char *Cp;                                       // 0x115bc: where the next byte of code goes
    char *start;                                    // 0x115c0: the instruction's first byte
    int fixups;                                     // 0x115c4: relocations are wanted
    long offset;                                    // 0x115c8: the instruction's offset in the section
    char rex;                                       // 0x115cc
    char field_115cd[3];
    _IMAGE_RELOCATION *lastReloc;                   // 0x115d0: the relocation of this instruction
    FixupState fixup;                               // 0x115d4
};
extern __declspec(thread) ThreadState tls_0;

// The ways to encode an opcode: up to six forms, tried one after another, and the opcode bytes of each.
struct FORM_TEMPLATE { char form[6]; };
struct OPBYTE_TEMPLATE { char byte[6]; };
enum {
    FORM_TYPE = 0x1f,
    FORM_SIGNED = 0x20,                             // the immediate may be a sign-extended byte
    FORM_DIRECTION = 0x40,                          // bit 1 of the opcode says which operand is the register
    FORM_WIDTH = 0x80,                              // bit 0 of the opcode is off for byte operands
};
extern const FORM_TEMPLATE Opcode_form[];
extern const OPBYTE_TEMPLATE Opcode_opbyte[];
extern const char Opcode_byte2[];                   // the second opcode byte, or the opcode extension times 8
extern const char Opcode_oprnum[];                  // the number of operands
extern const __int64 Opcode_dope[];                 // flags
extern const char *const g_10002764[];              // the nops of 1 to 15 bytes

void makeEA(Tuple *instr, Tuple *op, int number, char *allRex, int extra, unsigned char flag);
int immed(unsigned char opcode, Tuple *t, Tuple *u, int size, int extend, int extra, char trailing);
void immedcall(Tuple *t, int size, int disp);
void value(__int64 number, int size);
void span(tagSYMBOL *a, tagSYMBOL *b, int extra);
void labelimagebase(tagSYMBOL *sym);
int encodeAVXPrefix(Tuple *t, char *out, unsigned char rex, int w);
unsigned long MapOpcode(unsigned long opcode);
int CoIsLoneRet(Tuple *t);
int MdmIsFirstInstruction(Tuple *t);
void assert(const unsigned short *file, int line);
tagCOFF_RELOC *CoffGetNextRelocCommon(tagCOFF_RELOC *);
extern "C" void *__cdecl memcpy(void *, const void *, unsigned);

extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
extern "C" __declspec(dllimport) void __stdcall AcquireSRWLockExclusive(void **);
class rwlock {
    void *lock;
    int count;
    unsigned long owner;
public:
    __forceinline void AcquireExclusive()
    {
        unsigned long thread = GetCurrentThreadId();
        if (owner != thread) {
            AcquireSRWLockExclusive(&lock);
            owner = thread;
        }
        --count;
    }
    void Release();
};
extern rwlock *global_symtab_lock;
extern RelocNode *g_103e5fa0[1024];
extern void *(__fastcall *g_103e6fb4)(unsigned);

static __forceinline int KindOf(tagSYMBOL *sym) { int kind = sym->kind; __assume(kind != 0); return kind; }

// HashRelocInsert of coffemit/hash_reloc.cpp, inlined.
static __forceinline void InsertReloc(tagSYMBOL *sym, _IMAGE_RELOCATION *record)
{
    rwlock *lock = global_symtab_lock;
    lock->AcquireExclusive();
    unsigned key = sym->key;
    RelocNode *node = (RelocNode *)g_103e6fb4(sizeof(RelocNode));
    node->key = key;
    node->record = record;
    if (KindOf(sym) == 4 && sym->IsFlag15()) {
        node->next = sym->extraRelocs;
        sym->extraRelocs = node;
    } else if (KindOf(sym) == 3) {
        node->next = sym->relocs;
        sym->relocs = node;
    } else {
        unsigned bucket = key & 1023;
        node->next = g_103e5fa0[bucket];
        g_103e5fa0[bucket] = node;
    }
    lock->Release();
}

// code_fixrelative of output_fixups.cpp, inlined.
static __forceinline void FixRelative(unsigned long offset, tagSYMBOL *sym)
{
    tls_0.fixup.offset = offset;
    tls_0.fixup.type = -1;
    DATABUF *buf = tls_0.fixup.buf;
    unsigned index = sym->index;
    unsigned address = buf->start + offset;
    tagCOFF_RELOC *chunk = buf->relocs = CoffGetNextRelocCommon(buf->relocs);
    _IMAGE_RELOCATION *record = &chunk->records[chunk->count - 1];
    tls_0.newReloc = record;
    record->address = address;
    record->index = index;
    record->type = 4;
    if (!index)
        InsertReloc(sym, record);
    _IMAGE_RELOCATION *last = tls_0.newReloc;
    tls_0.newReloc = 0;
    tls_0.lastReloc = last;
}

// value of output_fixups.cpp, inlined.
static __forceinline void PutValue(__int64 number, int size)
{
    switch (size) {
    case 0: return;
    case 1: *tls_0.Cp = (char)number; break;
    case 2: *(short *)tls_0.Cp = (short)number; break;
    case 4: *(long *)tls_0.Cp = (long)number; break;
    default: *(__int64 *)tls_0.Cp = number; break;
    }
    tls_0.Cp += size;
}

// immedcall of immedcall_45f0.cpp, inlined.
static __forceinline void Fix(unsigned long offset, tagSYMBOL *sym)
{
    __assume(sym != 0);
    if (tls_0.fixups)
        FixRelative(offset, sym);
}

static __forceinline void PutCallTarget(Tuple *t, int size, int disp)
{
    tagSYMBOL *sym = t->symbol;
    Fix(tls_0.Cp - tls_0.start, sym);
    if (size == 6) {
        PutValue(0, 2);
        PutValue((__int64)disp, 4);
    } else {
        __int64 distance = disp;
        PutValue(distance, size);
    }
}

static __forceinline unsigned char KindOf(Tuple *t) { unsigned char kind = t->kind; __assume(kind != 0); return kind; }

static __forceinline unsigned long OpcodeOf(Tuple *t) { unsigned long opcode = t->opcode; __assume(opcode < 0x800); return opcode; }
#define IS_REG(t) ((t)->opcode == 0x4fb)
#define IS_REG_OF(t) (OpcodeOf(t) == 0x4fb)

// An immediate, or an address that is written like one.
#define IS_IMMEDIATE(t) ((t)->kind == 7 || (t)->kind == 4 || (t)->kind == 3 && (t)->opcode != 0x4fc || \
                         (t)->kind == 5 && ((t)->opcode == 0x502 || (t)->opcode == 0x503))

static __forceinline tagSYM *RegOf(Tuple *t) { tagSYM *reg = t->reg; __assume(reg != 0); return reg; }
#define IN_RANGE(t, first, last) (RegOf(t)->number >= (first) && RegOf(t)->number <= (last))
#define IS_MMX(t) (KindOf(t) == 1 && IN_RANGE(t, 0x68, 0x6f))
#define IS_SSE(t) (KindOf(t) == 1 && IN_RANGE(t, 0x90, 0x15f))
#define IS_VECTOR(t) (KindOf(t) == 1 && (IN_RANGE(t, 0x70, 0x7f) || IN_RANGE(t, 0x90, 0x15f)))
#define IS_CONTROL(t) (IS_REG(t) && (IN_RANGE(t, 0x53, 0x57) || IN_RANGE(t, 0x58, 0x5f)))
#define IS_SEGMENT(t) (IS_REG(t) && IN_RANGE(t, 0x45, 0x4a))

static __forceinline int IsInteger(const TupleType &type) { int kinds = 1 << type.Base() & 0x1e; __assume(kinds >= 0); return kinds; }
#define IS_INTEGER(type) IsInteger(type)

#define IS_SMALL_VECTOR(type) ((type).Base() == 0xc && (type).Size() <= 0x10 || (type).Base() == 0xd && (type).Size() <= 0x10 || \
                               (type).Base() == 0xe && (type).Size() <= 0x10)

template <int place> static __forceinline Tuple *NextOf(Tuple *t)
{
    if (t == 0)
        return 0;
    return t->next;
}
static __forceinline void Swap(Tuple *&a, Tuple *&b)
{
    Tuple *t = a;
    a = b;
    b = t;
}

// A branch to a function of another section, or to one that is not defined here: its distance is left to the linker.
#define IS_FAR_TARGET(target) (OpcodeOf(target) == 0x505 && (target)->symbol->kind == 4 || \
                               section && (target)->opcode == 0x506 && (target)->symbol->section != section)

// The flags of an opcode, read again at each test.
static __forceinline const __int64 *DopeOf(unsigned opcode) { const __int64 *d = &Opcode_dope[opcode]; __assume(d != 0); return d; }
#define DOPE(mask) (*DopeOf(t->opcode) & (mask))
static __forceinline int IntOf(Tuple *t) { int number = t->intValue; __assume(t != 0); return number; }
#define EMIT(byte) { char *&place = tls_0.Cp; *place++ = (char)(byte); }

// ModRM byte, SIB byte and displacement of `op`; `number` is the other register, or the opcode extension.
static __forceinline char *RexPlace(ThreadState *state) { __assume(state != 0); return &state->rex; }
static __forceinline void MakeEA(Tuple *t, Tuple *op, int number, char opcode) { makeEA(t, op, number, RexPlace(&tls_0), 0, opcode); }
#define MAKE_EA(op, number) MakeEA(t, op, number, opcode)
#define MAKE_EA_LATE(op, number) makeEA(t, op, number, RexPlace(&tls_0), 0, opcode)
static __forceinline int CodeOf(Tuple *t) { int code = t->reg->code; __assume(code >= 0); return code; }
static __forceinline int CodeAt(int number) { int code = tls_0.regs[number].code; __assume(code >= 0); return code; }
static __forceinline int Second(int gs) { gs += 0x80; __assume(gs >= 0x80); return gs; }
#define EXTENSION (Opcode_byte2[OpcodeOf(t)] >> 3)
#define IMMED(op, size, extend) immed(opcode, t, op, size, extend, 0, tls_0.rex)

// Writes the code of `t` to `out` and returns its length, 0 when `t` is no machine instruction. `offset` is its place in
// the section; `fixups`: relocations are written to `data` as well.
// @ 0x100c0f50 forced 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,485,36,354,44,45,46,47,48,49,50,51,52,53,54,55,56,62,63,64,57,58,59,60,61,299,300,301,302,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,173,174,175,176,260,261,109,93,94,95,96,114,115,162,163,97,98,99,100,101,102,103,104,105,106,116,117,107,108,37,38,39,40,41,42,43~,110,111,132,118,119,120,121,171,125,122,123,124,177,178,179,180,181,182,126,127,183,184,185,186,187,188,189,190,136,137,138,139,140,141,142,133,134,135,144,145,146,147,148,149,150,151,152,153,154,213,155,156,157,158,159,160,143,112,113,161,166,167,168,169,170,164,165,194,195,196,512,197,198,199,200,201,202,203,204,205,206,207,131,172,128,129,130,191,192,193,209,210,211,212,238,239,240,241,242,243,361,362,208,220,221,256,257,228,229,230,231,232,233,234,214,215,280,281,252,222,223,224,225,226,227,267,264,265,266,247,248,249,250,251,291,292,293,310,311,312,313,314,262,235,236,237,268,269,270,271,272,258,259,216,217,218,219,255,273,320,384,278,279,288,289,290,323,297,298,282,283,274,275,276,277,253,254,381,244,245,246,295,296,284,285,286,263,327,321,322,325,326,339,340,398,341,342,343,344,345,346,347,348,349,367,368,369,370,371,303,338,304,305,306,307,308,309,334,335,336,337,315,316,317,318,319,294,331,332,287,355,363,353~,396,397~,350,351,352,365,366,394,395,328,329,330,324,359,360,356,357,358,392,393,424,333,413,414,372,373,374,364,409,380,410,411,412,378,379,375,386,376,377,388,389,390,405,406,382,383,661,400,391,407,408,415,416,417,387,402,403,404,425,418,419,420,421,422,423,385,399,401,426,427/428,429,430,431,432,433,434,435,436,437,438,439,440,441,442,443,444,445,446,447,448,449,450,463,464,465,466,451,452,453,454,455,456,457,458,459,460,461,462,467,468,469,470,471,472,473,474,475,476,477,478,479,480,481,482,483,484~,486,487,488,489,490,491,492,493,494,495,496,497,498,499,500,501,502,503,504,505,506,507,508,509,510,511,567,513,514,515,516,517,518,519,520,521,522,523,524,525,526,527,528,529,530,531,532,533,534,535,536,537,538,539,540,541,542,543,544,587,588,589,545,546,547,548,549,550,551,552,553,554,555,556,557,558,559,560,561,562,563,564,565,566,568,569,570,571,572,573,574,575,576,577,578,579,580,581,582,583,584,585,586,590,591,592,593,594,595,596,597,598,599,600,601,602,603,604,605,606,607,608,609,610,611,612,613,614,615,616,617,618,619,620,621,622,623,624,625,626,627,628,629,630,631,632,633,634,635,636,637,638,639,640,641,643,644,645,642,646,647,648,649,650,651,652,653,654,655,656,657,658,659,660,664,662,663,690,665,666,667,669,670,671,672,673,674,675,676,677,678,679,680,681,682,683,684,685,686,687,688,689,668,691,692,693,694,695,696,697,698,699,700,701,702,703,704,705,706,707,708,709,710,711,712,713,714,715,716,717,718,719,720,721,722,723,724,725; lines docs/forced/100c0f50.txt
int decode(tagFUNC *, Tuple *t, char *out, long offset, int fixups, tagSYMBOL *section, DATABUF *data)
{
    char buf[0x40];                                 // rex at 0, the code from 1 on
    char *p = 0;
    int trailingByte = 0;                                    // the opcode byte that takes direction and width bits
    int size;
    int w;

    tls_0.lastReloc = 0;
    tls_0.fixup.offset = 0;
    if (t->opcode == 0 || t->opcode >= 0x4f5)
        return 0;

    switch (t->kind) {
    case 0xc:
        size = t->type.Size();
        break;
    case 0xe:
        size = 4;
        break;
    case 0xf:
        size = 0;
        break;
    case 0x11:                                      // a branch
        switch (t->opcode) {
        case 0xff: case 0x103: case 0x104:
            size = 4;
            break;
        case 0x100: case 0x102: case 0x107: case 0x129: case 0x12a: case 0x12b:
            size = 1;
            break;
        default:
            __assume(0);
        }
        break;
    default:
        __assume(0);
    }

    int n = Opcode_oprnum[t->opcode];
    Tuple *a, *b, *c, *d, *e;
    if (DOPE(0x800)) {
        a = t->dst;
        b = t->src;
    } else {
        a = t->src;
        b = NextOf<0>(a);
    }
    c = NextOf<1>(b);
    d = NextOf<2>(c);
    e = NextOf<3>(d);

    // vex.w
    switch (t->opcode) {
    case 0x2fd: case 0x302: case 0x307: case 0x308:
        w = a->type.Size() == 8;
        break;
    default:
        if (DOPE(0x2000000000))
            w = t->src->type.Size() == 8;
        else if (DOPE(0x4000000000))
            w = 1;
        else
            w = 0;
    }

    // xop
    if (DOPE(0x100000000)) {
        switch (t->opcode) {
        case 0x46b: case 0x46c:
            w = 1;
            break;
        case 0x46d: case 0x46e:
            w = t->src->type.Size() == 8;
            a = b;
            break;
        default:
            if (DOPE(0x800000000)) {                // one of the last two sources may be in memory: it comes first
                if (n == 3) {
                    if (c->kind == 1) {
                        w = 0;
                        Swap(b, c);
                    } else {
                        w = 1;
                    }
                } else {
                    w = 0;
                    if (d->kind != 1) {
                        Swap(c, d);
                        w = 1;
                    }
                }
            }
        }
    }

    // one operand goes into the vex prefix
    if (DOPE(0x8000000)) {
        switch (t->opcode) {
        case 0x2ff: case 0x300:
            w = c->type.Size() == 8;
            break;
        case 0x3b1: case 0x3b3: case 0x3b4: case 0x3b5: case 0x3b6: case 0x3b7: case 0x3b9: case 0x3ba:
            if (IS_IMMEDIATE(c))
                a = b;
            break;
        case 0x3b2: case 0x3b8:
            a = b;
            break;
        case 0x415: case 0x416:
            w = b->type.Size() == 8;
            break;
        case 0x476:                             // four arms with one body give the original's order of the stack slots; which cases stand in which arm is a guess
            c = 0;
            n--;
            break;
        case 0x4d8: case 0x4d9: case 0x4da: case 0x4db: case 0x4dc: case 0x4dd: case 0x4de:
        case 0x4df: case 0x4e5:
            c = 0;
            n--;
            break;
        case 0x4e0: case 0x4e1:
            c = 0;
            n--;
            break;
        case 0x4e6: case 0x4e7:
            c = 0;
            n--;
            break;
        case 0x479: case 0x47a: case 0x47b: case 0x47d: case 0x47e: case 0x47f: case 0x480: case 0x481:
        case 0x482: case 0x483: case 0x484: case 0x485:
            a = b;
            n--;
            break;
        }
        if (n > 2) {
            b = c;
            c = d;
            d = e;
            n--;
        }
    }

    // prefixes
    int length = 0;
    if (DOPE(0x20000000000)) {                      // xacquire, xrelease
        if (t->opcode > 0x4eb) {
            length++; *out++ = (char)0xf3;
        } else {
            length++; *out++ = (char)0xf2;
        }
    }
    if (DOPE(0x10000)) {                            // lock
        *out++ = (char)0xf0;
        length++;
    }
    if (DOPE(0x200)) {                              // fwait
        *out++ = (char)0x9b;
        length++;
    }
    if (size == 2 && !DOPE(0x21)) {                 // operand size
        *out++ = 0x66;
        length++;
    }
    int segment;                                    // segment override
    if (n > 0 && (segment = a->operandFlags >> 10 & 7) != 0 || n > 1 && (segment = b->operandFlags >> 10 & 7) != 0) {
        segment += 0x44;
        if (segment < 0x49)
            *out++ = (tls_0.regs[segment].code & 3) << 3 | 0x26;
        else
            *out++ = segment == 0x49 ? 0x64 : 0x65;
        length++;
    }

    // rex
    tls_0.rex = 0;
    buf[0] = 0x40;
    if (t->type.Base() == 5 || IS_SMALL_VECTOR(t->type)) {
        switch (t->opcode) {
        case 0x66: case 0x67:
            if (b->type.Size() == 8)
                tls_0.rex = 0x48;
            break;
        case 0x13e: case 0x328:
            if (size == 8 && b->type.Size() == 8)
                tls_0.rex = 0x48;
            break;
        case 0x256:
            tls_0.rex = 0x48;
            break;
        }
    } else if (size == 8) {
        switch (t->opcode) {
        case 0x74: case 0xe7: case 0xe9: case 0x11a: case 0x160: case 0x1d4:
        case 0x226: case 0x227: case 0x228: case 0x229: case 0x22d: case 0x22e: case 0x22f: case 0x230:
        case 0x28e: case 0x2c5: case 0x2c6: case 0x2c7: case 0x4e8:
            break;                                  // 64-bit without rex.w
        case 0xe8: case 0xea: case 0x2c8: case 0x2c9: case 0x2ca:
            tls_0.rex = 8;
            break;
        case 0x158:
            if (!IS_CONTROL(a) && !IS_CONTROL(b))
                tls_0.rex = 0x48;
            break;
        case 0x1fd:                                 // a push: two bytes long when it is the function's first instruction
            if (a->kind == 1 && MdmIsFirstInstruction(t))
                tls_0.rex = 0x40;
            break;
        default:
            tls_0.rex = 0x48;
        }
    } else if (t->opcode == 0x1fe) {
        if (MdmIsFirstInstruction(t))
            tls_0.rex = 0x40;
    } else if (t->opcode == 0x2c9 || t->opcode == 0x2ca || t->opcode == 0x2c8 || t->opcode == 0xea || t->opcode == 0xe8) {
        tls_0.rex = 8;
    } else if (t->opcode == 0x104) {
        tls_0.rex = 0x48;
    }

    tls_0.fixups = fixups;
    tls_0.offset = offset;
    tls_0.start = buf + 1;
    tls_0.fixup.buf = data;
    const char *form = Opcode_form[t->opcode].form;
    const char *opbyte = Opcode_opbyte[OpcodeOf(t)].byte;
    char *start = buf + 1;                          // where the opcode byte goes, behind 0f and the like
    int writeOpcode = 1;

    if (!DOPE(0x4000000) && !DOPE(0x100000000)) {
        // 66, unless the instruction works on mmx registers
        if (DOPE(0x400000) && !IS_MMX(a) && !IS_MMX(b)) {
            *out++ = 0x66;
            length++;
        }
        if (DOPE(0x10)) {                           // 0f
            *start++ = 0xf;
        } else if (DOPE(0x8000)) {                  // f3 0f
            switch (t->opcode) {
            case 0x46f: case 0x470: case 0x472: case 0x473:
                *start++ = (char)0xf3;
                break;
            default:
                *out++ = (char)0xf3;
                length++;
            }
            *start++ = 0xf;
        } else if (DOPE(0x20000)) {                 // 0f 0f: the opcode byte comes behind the operands
            *start++ = 0xf;
            *start++ = 0xf;
            tls_0.Cp = start;
            writeOpcode = 0;
        } else if (DOPE(0x100000)) {                // 66 0f
            *out++ = 0x66;
            length++;
            *start++ = 0xf;
        } else if (DOPE(0x200000)) {                // f2 0f
            *out++ = (char)0xf2;
            length++;
            *start++ = 0xf;
        } else if (DOPE(0x2000000)) {               // 0f 01
            *start++ = 0xf;
            *start++ = 1;
        } else if (DOPE(0x80000)) {                 // 0f 38, 0f 3a
            *start++ = 0xf;
            switch (t->opcode) {
            case 0x23d: case 0x241: case 0x242: case 0x245: case 0x246: case 0x247: case 0x248: case 0x24a: case 0x24d:
            case 0x26e: case 0x26f: case 0x270: case 0x271: case 0x272: case 0x273: case 0x274: case 0x275:
            case 0x2d4: case 0x2d5:
                trailingByte = 1;
                // and the opcode as for those that write their immediate themselves
            case 0x250: case 0x251: case 0x252: case 0x254: case 0x255: case 0x256:
                *start++ = 0x3a;
                break;
            default:
                *start++ = 0x38;
            }
        }
    }

    // The forms of the instruction, one after another: the opcode and the operands are written in the first one that fits.
    // `continue`: the form does not fit. `rest` is what is left to write after the switch: 1 a ModRM byte with the operands a and b,
    char opcode;                                    // not set for a 3DNow instruction, in the original neither
    int rest;                                       // 2 the operand and the count of a shift, 0 nothing
    // A 3DNow instruction (0f 0f above; its opcode byte comes behind the operands) enters this loop in its middle, behind
    // the part that writes the opcode, as in the original. The label `case 0` stands inside the loop for that alone: the
    // switch does what a jump into the loop would do. Every later round starts at the top of the loop.
    switch (writeOpcode) {
    default:
        for (;; opbyte++, form++) {
            tls_0.Cp = start;
            p = tls_0.Cp;
            EMIT(*opbyte);
            opcode = *opbyte;
            if (DOPE(0x10000000000)) {
                EMIT(Opcode_byte2[t->opcode]);
                p++;
            }
    case 0:
            rest = 0;
            switch (*form & FORM_TYPE) {
            case 1:                                     // reg, r/m or r/m, reg
                rest = 1;
                break;

            case 2:                                     // r/m, imm
                if (!IS_IMMEDIATE(b))
                    continue;
                MAKE_EA_LATE(a, EXTENSION);
                if (t->opcode == 0x13b) {
                    if (!IS_REG(a) && size > 4)
                        size = 4;
                } else if (size > 4) {
                    size = 4;
                }
                *p |= IMMED(b, size, *form & FORM_SIGNED);
                break;

            case 0x14:                                  // accumulator, imm
                if (!IS_REG(a) || a->reg->family->number != 1 || a->reg->number == 0x41 || !IS_IMMEDIATE(b))
                    continue;
                if ((*form & FORM_SIGNED) && b->opcode == 0x4f7 && (char)IntOf(b) == IntOf(b) &&
                    (size >= 4 || !(tls_0.mod->field_398 & 0x40) && size == 2))
                    continue;                           // the form with a sign-extended byte is shorter
                *p |= IMMED(b, size, 0);
                break;

            case 4:                                     // imm
                if (!IS_IMMEDIATE(a))
                    continue;
                *p |= IMMED(a, size, 1);
                break;

            case 3:                                     // accumulator, moffs
                if (IS_REG(a) && a->reg->family->number == 1 && a->reg->number != 0x41 && b->opcode == 0x504 && b->base) {
                    IMMED(b->base, 8, 0);
                    break;
                }
                if (IS_REG(b) && b->reg->family->number == 1 && a->opcode == 0x504 && b->reg->number != 0x41 && a->base) {
                    IMMED(a->base, 8, 0);
                    *p |= 2;
                    break;
                }
                continue;

            case 5:                                     // reg, imm with the register in the opcode
                if (!IS_REG(a) || !IS_IMMEDIATE(b))
                    continue;
                // A negative 32-bit value: the form with a sign-extended immediate is shorter.
                if (size == 8 && t->opcode == 0x13b && b->kind == 7 && b->longValue < 0 && b->longValue >= -0x80000000LL)
                    continue;
                {
                    int code = a->reg->code;
                    if (code > 7) {
                        if (code < 0x10) {
                            tls_0.rex |= 1;
                        } else {
                            code -= 0xf;
                            tls_0.rex |= 0x40;
                        }
                    }
                    *p |= code % 8;
                    if (size > 1)
                        *p |= 8;
                    IMMED(b, size, 0);
                }
                break;

            case 6:                                     // reg in the opcode
                if (!IS_REG(a) || size == 1)
                    continue;
                {
                    int code = a->reg->code;
                    if (code > 7)
                        tls_0.rex |= 1;
                    *p |= code % 8;
                }
                break;

            case 0xb:                                   // mov with a segment register
                if (IS_SEGMENT(a)) {
                    MAKE_EA(b, CodeOf(a) & 7);
                    *p |= 2;
                } else if (IS_SEGMENT(b)) {
                    MAKE_EA(a, CodeOf(b) & 7);
                } else {
                    continue;
                }
                break;

            case 0xc:  {                                // push or pop of a segment register
                if (!IS_SEGMENT(a))
                    continue;
                char *&place = tls_0.Cp;
                place = p = buf + 1;
                EMIT(*opbyte);
                if (a->reg->number <= 0x48) {
                    buf[1] |= (CodeOf(a) & 3) << 3;
                } else {                                // fs, gs: 0f a0, 0f a1, 0f a8, 0f a9
                    buf[1] = 0xf;
                    *place++ = Second(t->opcode != 0x1fd) | (CodeOf(a) & 7) << 3;
                }
                break;
            }

            case 8:                                     // short jump
                if (size != 1)
                    continue;
                if (a->kind == 4 || a->opcode == 0x508) {
                    IMMED(a, 1, -1);
                } else if (a->opcode == 0x502) {
                    a->opcode = MapOpcode(0x507);
                    IMMED(a, 1, -1);
                    a->opcode = MapOpcode(0x502);
                } else {
                    continue;
                }
                break;

            case 9:                                     // near call or jump
                if (size > 4)
                    continue;
                if (a->kind == 4 || a->opcode == 0x508) {
                    if (IS_FAR_TARGET(a)) {
                        int disp = 0;
                        if (t->kind == 0xe)
                            disp = t->callFlags & 2 ? 0x10 : 0;
                        PutCallTarget(a, 4, disp);
                    } else {
                        IMMED(a, 4, 0);
                    }
                } else if (a->opcode == 0x502) {
                    a->opcode = MapOpcode(0x507);
                    IMMED(a, 4, 0);
                    a->opcode = MapOpcode(0x502);
                } else {
                    continue;
                }
                break;

            case 0xa:                                   // far call or jump
                if (size != 6)
                    continue;
                if (t->kind == 4) {                     // of the instruction, not of a, and so never true: as in the original
                    if (IS_FAR_TARGET(a)) {
                        int disp = 0;
                        if (KindOf(t) == 0xe)
                            disp = t->callFlags & 2 ? 0x10 : 0;
                        immedcall(a, 6, disp);
                    } else {
                        IMMED(a, 6, 0);
                    }
                } else if (a->opcode == 0x502) {
                    a->opcode = MapOpcode(0x507);
                    IMMED(a, 6, 0);
                    a->opcode = MapOpcode(0x502);
                } else {
                    continue;
                }
                break;

            case 7:                                     // no operand
                if (Opcode_byte2[t->opcode])
                    EMIT(Opcode_byte2[OpcodeOf(t)]);
                break;

            case 0xd:                                   // the instructions that are like no other
                switch (t->opcode) {
                case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17:   // bt, btc, btr, bts
                    if (b->kind == 7) {
                        MAKE_EA_LATE(a, EXTENSION);
                        value(IntOf(b), 1);
                    } else {
                        form++;
                        opbyte++;
                        tls_0.Cp[-1] = *opbyte;
                        MAKE_EA(a, b->reg->code);
                    }
                    break;

                case 0x54: case 0x121: case 0x126:                                          // cmpxchg, xadd
                case 0x2b2:
                case 0x4ea: case 0x4eb: case 0x4ed: case 0x4ee:
                    MAKE_EA(a, b->reg->code);
                    if (size != 1)
                        *p |= 1;
                    break;

                case 0x60: case 0x63: case 0x6d:        // conversions between mmx and xmm registers
                    rest = 1;
                    break;

                case 0xd4: case 0xd7:                   // fst, fstp
                    if (IS_REG(a)) {
                        *p |= 4;
                        MAKE_EA_LATE(a, EXTENSION);
                        break;
                    }
                    // and then as fld
                case 0xb2:                              // fld
                    if (size != 8)
                        continue;
                    if (t->opcode == 0xb2 && IS_REG(b))
                        continue;
                    *p |= 2;
                    if (t->opcode == 0xb2)
                        a = b;
                    MAKE_EA_LATE(a, (Opcode_byte2[t->opcode] | 0x28) >> 3);
                    break;

                case 0xa9:                              // fild, fistp
                    size = b->type.Size();
                    // and then as fistp
                case 0xae:
                    if (size != 8)
                        continue;
                    *p |= 4;
                    if (t->opcode == 0xa9)
                        a = b;
                    MAKE_EA_LATE(a, (Opcode_byte2[t->opcode] | 0x28) >> 3);
                    break;

                case 0xc7: case 0xd8:                   // fnstsw ax
                    if (!IS_REG(a))
                        continue;
                    MAKE_EA(a, 4);
                    break;

                case 0xf5:                              // imul reg, imm
                    if (KindOf(b) != 7)
                        continue;
                    { char *first = buf + 1;            // the opcode byte moves to the front
                    *first = *p; p = first;
                    tls_0.Cp = first + 1;
                    MAKE_EA(a, a->reg->code);
                    *first |= IMMED(b, size, 1); }
                    break;

                case 0x2b3:                             // xchg
                    if (size == 1)
                        continue;
                    if (IS_REG(a) && a->reg->family->number == 1 && a->reg->number != 0x41 && IS_REG(b)) {
                        int code = b->reg->code;
                        if (code > 7) {
                            if (code < 0x10) {
                                tls_0.rex |= 4;
                            } else {
                                code -= 0xf;
                                tls_0.rex |= 0x40;
                            }
                        }
                        *p |= code % 8;
                        break;
                    }
                    if (IS_REG(b) && b->reg->family->number == 1 && b->reg->number != 0x41 && IS_REG(a)) {
                        int code = a->reg->code;
                        if (code > 7) {
                            if (code >= 0x10) {
                                code -= 0xf;
                                tls_0.rex |= 0x40;
                            } else {
                                tls_0.rex |= 1;
                            }
                        }
                        *p |= code % 8;
                        break;
                    }
                    continue;

                case 0x7f:                              // enter
                    value(IntOf(a), 2);
                    value(IntOf(b), 1);
                    break;

                case 0x214:                             // retf
                    *p |= 8;
                    // and then as ret
                case 0x82: case 0x212:                  // ret
                    if (CoIsLoneRet(t) || IntOf(a) != 0)
                        value(IntOf(a), 2);
                    else
                        *p |= 1;
                    break;

                case 0x213:                             // rep ret
                    tls_0.Cp = buf + 1;
                    value(0xc3f3, 2);
                    break;

                case 0xfa: case 0xfb:                   // int 3, int n
                    if (IntOf(a) != 3) {
                        *p |= 1;
                        EMIT(IntOf(a));
                    }
                    break;

                case 0xff:                              // jcc near
                    *p = 0xf;
                    EMIT(t->condition & 0x1f | opbyte[1]);
                    if (KindOf(a) == 4 && (IS_FAR_TARGET(a)))
                        immedcall(a, size, 0);
                    else
                        IMMED(a, size, 0);
                    break;

                case 0x100:                             // jcc short
                    *p |= t->condition & 0x1f;
                    IMMED(a, size, -1);
                    break;

                // sse moves with one opcode to load and another to store
                case 0x13c: case 0x13d: case 0x141: case 0x145: case 0x146: case 0x148: case 0x149:
                case 0x154: case 0x155: case 0x159: case 0x15a: case 0x15e: case 0x15f:
                case 0x32d: case 0x332:
                    if (!IS_SSE(a))
                        *p |= 1;
                    rest = 1;
                    break;

                case 0x142: case 0x143:                 // movdqa, movdqu; the bit is set in two places, as in the original
                    if (KindOf(a) == 1) {
                        if (!IN_RANGE(a, 0x90, 0x15f))
                            *p |= 0x10;
                    } else
                        *p |= 0x10;
                    rest = 1;
                    break;

                case 0xf8:                              // in
                    if (b->opcode == 0x4f7) {
                        *p = opbyte[1];
                        EMIT(IntOf(b));
                    }
                    if (!DOPE(1) && size != 1)
                        *p |= 1;
                    break;

                case 0xf6:                              // imul reg, r/m, imm
                    MAKE_EA(b, a->reg->code);
                    *p |= IMMED(b->next, size, 1);
                    break;

                case 0x74:                              // data in the code
                    tls_0.Cp = buf + 1;
                    if (a->kind == 4) {
                        if (KindOf(b) == 4)
                            span(a->symbol, b->symbol, 0);
                        else
                            labelimagebase(a->symbol);
                    } else {
                        if (size == 8)
                            value(a->intValue, 4);
                        else
                            value(a->intValue, size);
                    }
                    break;

                case 0x289: case 0x28b:                 // shld, shrd
                    MAKE_EA(a, b->reg->code);
                    if (IS_REG(b->next))
                        *p |= 1;
                    else
                        EMIT(IntOf(b->next));
                    break;

                case 0x2b8: case 0x2b9: case 0x2ba: case 0x2bb:                     // cmppd: the predicate comes last
                    trailingByte = 1;
                    rest = 1;
                    break;

                case 0x31a: case 0x31c:                 // vmaskmov
                    if (a->kind != 1) {
                        if (IS_VECTOR(b)) {
                            *p += 2;
                        } else {
                            assert(L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\amd64\\code.c", 0x7cb);
                            __assume(0);
                        }
                    }
                    rest = 1;
                    break;

                // avx moves with one opcode to load and another to store
                case 0x326: case 0x327: case 0x32f: case 0x334: case 0x33e: case 0x342: case 0x344: case 0x345:
                    if (!IS_VECTOR(a))
                        ++*p;
                    rest = 1;
                    break;

                case 0x32a: case 0x32b:                 // vmovdqa, vmovdqu
                    if (!IS_VECTOR(a))
                        *p |= 0x10;
                    rest = 1;
                    break;

                case 0x33c:                             // vmovq
                    if (IS_VECTOR(a) && (IS_VECTOR(b) || b->kind != 1)) {
                        rest = 1;
                        break;
                    }
                    if (a->kind != 1) {
                        t->opcode = MapOpcode(0x33d);
                        *p = 0xd6;
                        rest = 1;
                        break;
                    }
                    t->opcode = MapOpcode(0x328);
                    *p = 0x6e;
                    // and then as vmovd
                case 0x328:                             // vmovd
                    if (IS_INTEGER(a->type) && a->type.Size() == 8)
                        tls_0.rex = 0x48;
                    else if (IS_INTEGER(b->type) && b->type.Size() == 8)
                        tls_0.rex = 0x48;
                    if (IS_SSE(b)) {
                        if (a->kind == 1)
                            Swap(a, b);
                        *p |= 0x10;
                    }
                    rest = 1;
                    break;

                case 0x2be:                             // extrq
                    MAKE_EA(a, 0);
                    IMMED(b, 1, 0);
                    IMMED(c, 1, 0);
                    break;

                case 0x2c0: {                           // insertq
                    Tuple *length = c, *index = d;
                    MAKE_EA(b, a->reg->code);
                    IMMED(length, 1, 0);
                    IMMED(index, 1, 0);
                    break;
                }

                case 0x250: case 0x251: case 0x252: case 0x375: case 0x376: case 0x377: case 0x379: case 0x475:     // pextrb
                    MAKE_EA(a, b->reg->code);
                    { Tuple *first = t->src; IMMED(first->next, 1, 0); }
                    break;

                case 0x276: case 0x277: case 0x278: case 0x279: case 0x27a: case 0x27b: case 0x27c: case 0x27d:     // setcc
                    *p |= OpcodeOf(t) - 0x276;
                    rest = 1;
                    break;
                case 0x27e: case 0x27f: case 0x280: case 0x281:                         // three arms, as with 0x476; the split is a guess as well
                    *p |= OpcodeOf(t) - 0x276;
                    rest = 1;
                    break;
                case 0x282: case 0x283: case 0x284: case 0x285:
                    *p |= OpcodeOf(t) - 0x276;
                    rest = 1;
                    break;

                case 0x46d: case 0x46e:                 // lwpval, lwpins
                    MAKE_EA_LATE(a, EXTENSION);
                    IMMED(b, 4, 0);
                    break;

                // 0x4c2 (vextracti128) is a guess: the original has at least one more number here, between 0x46f and 0x4e9 and
                // not 0x475. No instruction in that range has this form, so the case is never reached, whichever it is.
                case 0x22d: case 0x247: case 0x30f: case 0x310: case 0x4c2: case 0x4ef:                 // vmread, extractps
                    MAKE_EA(a, b->reg->code);
                    break;

                case 0x4f0:                             // xbegin to the next instruction
                    value(0, 4);
                    break;

                case 0x4f2:                             // xabort
                    { char number = a->intValue; value(number, 1); }
                    break;

                case 0x4f3: case 0x4f4:                 // xend, xtest: no operands
                    rest = 0; break;        // 0 already; the store decides which jumps share a block at the end

                default:
                    __assume(0);
                case 0x170:                             // out
                    if (a->opcode == 0x4f7) {
                        *p = opbyte[1];
                        EMIT(IntOf(a));
                    }
                    if (!DOPE(1) && size != 1)
                        *p |= 1;
                    break;

                case 0x158: {                           // mov with a control, debug or test register
                    Tuple *other;
                    unsigned number;
                    if (IS_REG(a) && IN_RANGE(a, 0x53, 0x67)) {
                        *p |= 2;
                        other = b;
                        number = a->reg->number;
                    } else {
                        number = b->reg->number;
                        other = a;
                    }
                    if (number == 0x57)                 // cr8
                        tls_0.rex |= 4;
                    if (other->reg->family->number >= 9)
                        tls_0.rex |= 1;
                    if (number >= 0x58 && number <= 0x5f)
                        *p |= 1;
                    else if (number >= 0x60 && number <= 0x67)
                        *p |= 4;
                    EMIT(0xc0 | (CodeAt(number) & 7) << 3 | CodeOf(other) & 7);
                    break;
                }

                case 0x16a: case 0x16b:                 // nop: `size` bytes of padding
                    if (size == 0)
                        size = t->padding;
                    tls_0.Cp--;
                    while (size >= 15) {
                        memcpy(tls_0.Cp, g_10002764[15 - 1], 15);
                        tls_0.Cp += 15;
                        size -= 15;
                    }
                    if (size) {
                        memcpy(tls_0.Cp, g_10002764[size - 1], size);
                        tls_0.Cp += size;
                    }
                    break;

                case 0x1b2: case 0x1de: case 0x1df: case 0x1e0: case 0x1e1:         // pextrw, pshufd, pshufhw, pshuflw, pshufw
                    MAKE_EA(b, a->reg->code);
                    { Tuple *first = t->src; IMMED(first->next, 1, 0); }
                    break;

                case 0x1c8:                             // pinsrw; apart from the next arm, a guess that keeps the original's two block ends
                    MAKE_EA(b, a->reg->code);
                    { Tuple *second = t->src->next; IMMED(second->next, 1, 0); }
                    break;

                case 0x254: case 0x255: case 0x256: case 0x28c: case 0x28d:                 // pinsrw, pinsrb, shufps
                case 0x381: case 0x382: case 0x383: case 0x384: case 0x3d5: case 0x3d6:
                    MAKE_EA(b, a->reg->code);
                    { Tuple *second = t->src->next; IMMED(second->next, 1, 0); }
                    break;

                case 0x151:                             // movq
                    if (IS_SSE(a)) {
                        if (KindOf(b) == 1 && b->type.Size() == 8 && !(b->kind == 1 && IN_RANGE(b, 0xf0, 0x11f))) {
                            tls_0.rex = 0x48;           // from a general register: 66 rex.w 0f 6e
                            start[-1] = 0xf;
                            start[0] = 0x6e;
                        } else {                        // f3 0f 7e
                            out[-1] = 0xf3;
                            start[-1] = 0xf;
                            start[0] = 0x7e;
                        }
                        rest = 1;
                        break;
                    }
                    if (IS_SSE(b)) {
                        if (a->kind == 1 && a->type.Size() == 8) {
                            Swap(a, b);                 // to a general register: 66 rex.w 0f 7e
                            tls_0.rex = 0x48;
                            start[-1] = 0xf;
                            start[0] = 0x7e;
                        } else {                        // 66 0f d6
                            start[0] = 0xd6;
                        }
                        rest = 1;
                        break;
                    }
                    // and then as movd
                case 0x13e:                             // movd
                    if (IS_MMX(b) || IS_SSE(b)) {
                        if (a->kind == 1)
                            Swap(a, b);
                        *p |= 0x10;
                    }
                    rest = 1;
                    break;

                }
                break;

            case 0xe: {                                 // x87 with a memory operand or a register
                Tuple *u = b;
                if (n == 1) {
                    MAKE_EA_LATE(a, EXTENSION);
                    break;
                }
                if (!IS_REG(u) && (*form & FORM_DIRECTION ? size == 2 : size == 8))
                    *p |= 4;
               MAKE_EA_LATE(u, EXTENSION);
                break;
            }

            case 0x15: {                                // x87 arithmetic
                if (a->reg->number != 0x4b || IS_REG(b) && b->reg->number == 0x4b) {
                    *p |= 4;
                    MAKE_EA_LATE(a, opbyte[1]);
                    break;
                }
                Tuple *u = b;
                if (!IS_REG(u) && (*form & FORM_DIRECTION ? size == 2 : size == 8))
                    *p |= 4;
               MAKE_EA_LATE(u, EXTENSION);
                break;
            }

            case 0x16:                                  // sse shifts
                if (b->kind == 7) {
                    MAKE_EA_LATE(a, EXTENSION);
                    value(IntOf(b), 1);
                    break;
                }
                *p = opbyte[1];
                rest = 1;
                break;

            case 0xf: {                                 // x87 with an integer in memory
                Tuple *u = a;
                if (IS_REG(a))
                    u = b;
                if (!IS_REG(u) && (*form & FORM_DIRECTION ? size == 2 : size == 8))
                    *p |= 4;
               MAKE_EA_LATE(u, EXTENSION);
                break;
            }

            case 0x10: {                                // r/m with an opcode extension
                Tuple *u = a; MAKE_EA_LATE(u, EXTENSION);
                break; }

            case 0x11:                                  // two opcode bytes, the first a prefix: rex goes between them
                EMIT(Opcode_byte2[t->opcode]);
                p++;
                break;

            case 0x12:                                  // shifts and rotates
                rest = 2;                               // behind the switch: read off the order of the blocks, a guess
                break;
            case 0x13:                                  // r/m with an opcode extension
                MAKE_EA(a, EXTENSION);
                break;

            case 0x17:                                  // sse compares: the predicate is a part of the opcode
                MAKE_EA(b, a->reg->code);
                EMIT(Opcode_byte2[t->opcode]);
                break;

            default:
                __assume(0);
            }

            if (rest == 1) {
                if (n == 1) {
                    MAKE_EA(a, EXTENSION);
                } else if (!IS_REG(a)) {
                    MAKE_EA(a, b->reg->code);
                } else {
                    MAKE_EA(b, a->reg->code);
                    if (*form & FORM_DIRECTION)
                        *p |= 2;
                }
            } else if (rest == 2) {
                MAKE_EA_LATE(a, EXTENSION);
                if (IS_REG(b))
                    *p |= opbyte[1];
                else if (IntOf(b) == 1)
                    *p |= 0x10;
                else
                    value(IntOf(b), 1);
            }
            break;
        }

    }
    if (!DOPE(1) && (*form & FORM_WIDTH) && size != 1)
        *p |= 1;
    if (DOPE(0x20000))
        EMIT(*opbyte);
    if (trailingByte)
        EMIT(IntOf(b->next));

    if (DOPE(0x4000000) || DOPE(0x100000000)) {
        length = encodeAVXPrefix(t, out, tls_0.rex & 0xf, w);
        out += length;
        tls_0.rex = 0;
        switch (t->opcode) {
        case 0x33d:                                 // back to the opcode that it was before
            t->opcode = MapOpcode(0x33c);
            break;
        case 0x2e1: case 0x371: case 0x373: case 0x3ab:                         // imm8, if there is one
            if (c->opcode == 0x4f7)
                EMIT(c->intValue);
            break;
        case 0x2e6: case 0x2e7: case 0x2ed: case 0x2ee: case 0x2ef: case 0x2f0: // imm8
        case 0x30d: case 0x30e: case 0x30f: case 0x310: case 0x315: case 0x316: case 0x346: case 0x35c:
        case 0x362: case 0x363: case 0x368: case 0x369: case 0x36e: case 0x36f: case 0x370: case 0x378:
        case 0x3ac: case 0x3ad: case 0x3cf: case 0x3d0: case 0x3d1: case 0x3d2:
        case 0x432: case 0x433: case 0x434: case 0x435: case 0x436: case 0x437: case 0x438: case 0x439:
        case 0x448: case 0x449: case 0x44a: case 0x44b:
        case 0x4c2: case 0x4c3: case 0x4c4: case 0x4cb: case 0x4cc: case 0x4ce: case 0x4e4:
            EMIT(c->intValue);
            break;
        case 0x2e8: case 0x2e9: case 0x361:         // the fourth register, in the high half of the last byte
        case 0x41e: case 0x41f: case 0x420: case 0x421: case 0x422: case 0x423: case 0x424: case 0x425:
        case 0x426: case 0x427: case 0x428: case 0x429: case 0x42a: case 0x42b: case 0x42c: case 0x42d:
        case 0x42e: case 0x42f: case 0x430: case 0x431:
        case 0x43a: case 0x43b: case 0x43c: case 0x43d: case 0x43e: case 0x43f: case 0x440: case 0x441:
        case 0x442: case 0x443: case 0x444: case 0x445: case 0x446: case 0x447:
            EMIT(c->reg->code << 4);
            break;
        case 0x41c: case 0x41d:                     // the fourth register and a selector
            EMIT(c->reg->code << 4 | IntOf(d));
            break;
        case 0x47c:                                 // bextr: imm32
            value(c->intValue, 4);
            break;
        }
    }

    if (fixups && tls_0.lastReloc) {
        // The relocation counts from the end of its field, the processor from the end of the instruction.
        unsigned long end = tls_0.Cp - tls_0.start - 4;
        if (tls_0.fixup.offset != end) {
            switch (tls_0.lastReloc->type) {
            case 3: case 0xb: case 0xc:             // relative to the image or to a section
                break;
            case 1:                                 // a 64-bit address
                if (tls_0.fixup.type > 4)
                    break;
            default:
                switch (end - tls_0.fixup.offset) {
                case 1: tls_0.lastReloc->type = 5; break;
                case 2: tls_0.lastReloc->type = 6; break;
                case 3: tls_0.lastReloc->type = 7; break;
                case 4: tls_0.lastReloc->type = 8; break;
                case 5: tls_0.lastReloc->type = 9; break;
                default:
                    assert(L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\amd64\\code.c", 0x9e3);
                    __assume(0);
                }
            }
        }
        int prefix = length;
        if (tls_0.rex)
            prefix++;
        if (prefix && tls_0.lastReloc)
            tls_0.lastReloc->address += prefix;
    }

    char *from;
    if (tls_0.rex) {
        from = buf;
        if ((*form & FORM_TYPE) == 0x11) {
            char last = buf[1];
            buf[1] = tls_0.rex;
            buf[0] = last;
        } else {
            buf[0] |= tls_0.rex;
        }
    } else {
        from = buf + 1;
    }
    char *to = out;
    while (from != tls_0.Cp)
        *to++ = *from++;
    tls_0.Cp = to;
    return to - out + length;
}
