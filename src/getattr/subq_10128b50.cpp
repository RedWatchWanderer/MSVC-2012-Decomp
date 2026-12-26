// build: ltcg /O2 /GS /Zc:wchar_t-
// getattrib (getattr.obj): reads what the IL stream holds behind an opcode into a node: type, symbol, number, ...

extern "C" __declspec(dllimport) char *__cdecl strstr(const char *, const char *);

struct tagMOD {
    char field_0[0x354];
    int hasTypeIndex;               // 0x354: a type record is followed by a type index
    char field_358[0x398 - 0x358];
    unsigned flags398;              // 2: managed types are kept
};
struct tagSYMTAB;
struct tagSYMBOL {
    int field_0;
    const char *name;               // 0x04
};
struct tagFUNC {
    char field_0[0x18];
    tagSYMTAB *symtab;              // 0x18
    char field_1c[0xe8 - 0x1c];
    unsigned flags;                 // 0xe8: 0x8000: names __ImageBase
};
struct tagILMAP {
    char *cursor;
};
enum p1opcodes_e { P1OP_0 };

enum TyBaseType { TyFloat = 5, TyStruct = 6 };
enum TyFEAlign { DefaultAlign = 0 };

#pragma pack(push, 4)
struct s_realt {
    double value;
    short field_8;
    short precision;                // 0x0a: the size in bytes
};
#pragma pack(pop)

class TupleType {
    void Init(TyBaseType base, unsigned short size, TyFEAlign align);
    friend TupleType ParsePackLength(unsigned long, unsigned short, unsigned short);
    friend struct Called;
public:
    unsigned bits;
    TupleType() {}
    TupleType(const TupleType &other) : bits(other.bits) {}
    __forceinline unsigned BaseType() const { return bits >> 12 & 0x1f; }
    static bool EquivType(const TupleType &, const TupleType &);
    // Init's body, for the places where the original has Init inlined.
    __forceinline void Set(unsigned base, unsigned short size) {
        unsigned low = size & 0xfff; __assume(low < 0x1000);
        unsigned high = (base & 0x1f) << 12; __assume(high != 1);
        bits = high | low;
    }
};

struct tagNODE {
    unsigned op;                    // 0x00
    TupleType type;                 // 0x04
    unsigned size;                  // 0x08
    unsigned short flags;           // 0x0c
    short field_e;
    union {
        unsigned structSize;        // 0x10
        short bitfield;
    };
    int field_14;
    union {                         // 0x18
        __int64 number;
        long shortNumber;
        char *string;
        tagSYMBOL *label;
        s_realt real;
    };
    tagSYMBOL *symbol;              // 0x28
    union {                         // 0x2c
        char kind;
        short pragma;
        long value;
        tagSYMBOL *second;
    };
    unsigned char align;            // 0x30
};

struct TypeBits {
    unsigned size : 12;
    unsigned base : 5;
    unsigned rest : 15;
};

class ValidateNoWorkerWrite;
template<class T, class Policy> class AccessControlled { public: T value; };
extern AccessControlled<int, ValidateNoWorkerWrite> QuestionHasCorsig, LongTypeIndex, BitfieldoptSupported;

namespace TypeSystem {
class Builder {
public:
    int ShouldBuildTypes(tagMOD *);
    tagSYMBOL *LookUpSymbolInSSRMap(unsigned long, tagMOD *);
};
extern AccessControlled<Builder *, ValidateNoWorkerWrite> builder;
}

struct ThreadState {
    char field_0[0x850];
    tagMOD *module;                 // 0x850
    char field_854[0xdca0 - 0x854];
    TypeBits pointerType;           // 0xdca0
    TypeBits referenceType;         // 0xdca4
    char field_dca8[0xdd30 - 0xdca8];
    int quiet;                      // 0xdd30: no warnings about constants
    char field_dd34[0x12404 - 0xdd34];
    int field_12404;                // which kinds of managed types were seen
    int field_12408;
    int field_1240c;
    int field_12410;
    int field_12414;
};
__declspec(thread) ThreadState tls_0;
extern const char g_10016774[];                                         // "__ImageBase"
extern const TupleType g_103e7374;                                      // a float of four bytes
extern const TupleType g_103e7378, g_103e737c, g_103e7380, g_103e7384, g_103e7388;
extern const TupleType g_103e738c, g_103e7390, g_103e7394, g_103e7398;
extern const unsigned short Expdat_nodeattrib[];
extern const unsigned char Expdat_ilattrib[];

short shread(tagILMAP *);
long loread(tagILMAP *);
unsigned long keyread(tagILMAP *);
void tiskip(tagILMAP *);
s_realt rtread(tagILMAP *);
void zsread(tagILMAP *, char *, int);
char *getmem(unsigned, unsigned);
void read_pragma_info(tagILMAP *, tagNODE *);
tagSYMBOL *symtablook(tagSYMTAB *, unsigned long);
tagSYMBOL *symtablook(tagMOD *, tagSYMTAB *, unsigned long);
int __cdecl _FMcheck(double *, short, int);
void __cdecl warning(unsigned, int, ...);
__declspec(noreturn) void __cdecl fatal(int, ...);
__declspec(noreturn) void assert(const unsigned short *, int);
#define THIS_FILE L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\getattr.c"

// Bodies of small callees, kept as calls: the original was linked as a whole program and knew what they read. The matched ones
// are in fmath/fmrt_r4.cpp, fgopt/equivtype.cpp, tupleType/init.cpp and pack.cpp. _FMrt_r4 differs from its matched body: that
// one checks a copy of the value, this one the caller's value itself. With the copy c2 leaves out getattrib's security cookie.
extern "C" __declspec(noinline) int __cdecl _FMrt_r4(const s_realt *src, float *out)
{
    *out = (float)src->value;
    return _FMcheck((double *)&src->value, 4, 1);
}
__declspec(noinline) bool TupleType::EquivType(const TupleType &a, const TupleType &b) { return a.bits == b.bits; }
__declspec(noinline) void TupleType::Init(TyBaseType base, unsigned short size, TyFEAlign)
{
    Set(base, size);
}
__declspec(noinline) TupleType ParsePackLength(unsigned long n, unsigned short, unsigned short)
{
    TupleType init;
    TupleType result = g_103e7378;
    switch (n) {
    case 16: result = g_103e737c; break;
    case 17: result = g_103e7380; break;
    case 18: result = g_103e7384; break;
    case 29: result = g_103e7388; break;
    case 30: result = g_103e738c; break;
    case 31: result = g_103e7390; break;
    case 8:
        init.Init(TyStruct, 8, DefaultAlign);
        result = init;
        break;
    }
    return result;
}

// The assumption keeps the field's own mask apart from the shift that follows (as in subq_1007d490.cpp).
static __forceinline unsigned BaseOf(const TypeBits *t) { unsigned base = t->base; __assume(t != 0); return base; }
static __forceinline char cread(tagILMAP *map) { return *map->cursor++; }
static __forceinline unsigned char ReadByte(tagILMAP *map)
{
    unsigned char byte = *map->cursor++;
    return byte;
}

// The readers of ioin.obj and p2symtab.obj, which the original has inlined in the cases it met often.
static __forceinline unsigned long ReadKey(tagILMAP *map)
{
    unsigned long low = 0, high = 0;
    char *bytes = (char *)&low;
    bytes[0] = cread(map);
    bytes[1] = cread(map);
    if (bytes[1] < 0) {
        bytes[1] &= 0x7f;
        ((char *)&high)[2] = cread(map);
        ((char *)&high)[3] = cread(map);
        low |= high >> 1;
    }
    return low;
}
static __forceinline long ReadLong(tagILMAP *map)
{
    long value = 0;
    char c = cread(map);
    if (c != -128)
        return c;
    ((char *)&value)[0] = cread(map);
    ((char *)&value)[1] = cread(map);
    ((char *)&value)[2] = cread(map);
    ((char *)&value)[3] = cread(map);
    return value;
}
static __forceinline short ReadShort(tagILMAP *map)
{
    short value = 0;
    char c = cread(map);
    if (c != -128)
        return c;
    ((char *)&value)[0] = cread(map);
    ((char *)&value)[1] = cread(map);
    return value;
}
static __forceinline __int64 ReadInt64(tagILMAP *map)
{
    __int64 value = 0;
    char c = cread(map);
    if (c != -128)
        return c;
    ((char *)&value)[0] = cread(map);
    ((char *)&value)[1] = cread(map);
    ((char *)&value)[2] = cread(map);
    ((char *)&value)[3] = cread(map);
    ((char *)&value)[4] = cread(map);
    ((char *)&value)[5] = cread(map);
    ((char *)&value)[6] = cread(map);
    ((char *)&value)[7] = cread(map);
    return value;
}
static __forceinline void SkipTypeIndex(tagILMAP *map)
{
    char *p = map->cursor;
    char c;
    do {
        c = *p++;
        map->cursor = p;
    } while (c < 0);
}
static __forceinline tagSYMBOL *LookUp(tagSYMTAB *table, unsigned long key)
{
    return symtablook(tls_0.module, table, key);
}

// A number of one, two or three bytes; the first byte says how many. The cast in the second case changes no value: without
// it c2 reads the first byte once for all cases and above the test.
template<int Site> static __forceinline unsigned ReadPacked(tagILMAP *map)
{
    unsigned char first = cread(map);
    unsigned result;
    if (first & 0x80) {
        unsigned char second = cread(map);
        unsigned prefix = first;
        if (prefix & 0x40) {
            unsigned char third = cread(map);
            result = (((second & 0x7f) << 8) | (prefix & 0x7f)) << 8 | third;
        } else
            result = ((prefix & 0x7f) << 8) | second;
    } else {
        result = first;
    }
    return result;
}

// A number in groups of seven bits, the lowest first.
template<int Site> static __forceinline unsigned ReadGroups(tagILMAP *map)
{
    unsigned value = 0;
    int shift = 0;
    unsigned char group;
    do {
        group = ReadByte(map);
        value |= (group & 0x7f) << shift;
        shift += 7;
    } while (group & 0x80);
    return value;
}

// A type made with Init, called or inlined. The original has the one or the other from place to place: its profile decided
// that. Called, Inlined and Forms are our way to say which; they are not in the original.
struct Called {
    static __forceinline TupleType Make(unsigned base, unsigned short size)
    {
        TupleType t;
        t.Init((TyBaseType)base, size, DefaultAlign);
        return t;
    }
};
struct Inlined {
    static __forceinline TupleType Make(unsigned base, unsigned short size)
    {
        TupleType t;
        t.Set(base, size);
        return t;
    }
};
// The same without the second mask on the base, which c2 has dropped in two of the three places.
struct InlinedOnce {
    static __forceinline TupleType Make(unsigned base, unsigned short size)
    {
        TupleType t;
        unsigned low = size & 0xfff; __assume(low < 0x1000);
        t.bits = low | base << 12;
        return t;
    }
};
template<int Site> struct Forms { typedef InlinedOnce Pointer; typedef Called Float; typedef Called Struct; };
template<> struct Forms<1> { typedef InlinedOnce Pointer; typedef Inlined Float; typedef Inlined Struct; };
template<> struct Forms<3> { typedef Inlined Pointer; typedef Inlined Float; typedef Called Struct; };

// do_type is inlined in three places, and the original's profile was another one in each: Site tells the copies apart, so
// that each can be given its own (guessed) counts. It changes nothing else.
template<int Site> struct TypeReader {
    // p2type(kind, size, 0, 0)
    static __forceinline TupleType Type(unsigned kind, unsigned long size)
    {
        TupleType type = g_103e7378;
        switch (kind) {
        case 0:
            type = g_103e7378;
            break;
        case 1:
            type.bits = (size & 0xfff) | 0x1000;
            break;
        case 2:
            type.bits = (size & 0xfff) | 0x2000;
            break;
        case 3:
        case 11:
        case 12:
            type = Forms<Site>::Pointer::Make(BaseOf(&tls_0.pointerType), (unsigned short)size);
            break;
        case 4:
            type = Called::Make(tls_0.referenceType.base, (unsigned short)size);
            break;
        case 5:
        case 10:
            type = Forms<Site>::Float::Make(TyFloat, (unsigned short)size);
            break;
        case 7:
            if (!size)
                type = g_103e7394;
            else
                type = Called::Make(TyStruct, (unsigned short)size);
            break;
        case 6:
            if (size >= 0x1000) size = 0;
            type = Forms<Site>::Struct::Make(TyStruct, (unsigned short)size);
            break;
        case 13:
            type = ParsePackLength(size, 0, 0);
            break;
        case 14: type = g_103e7398; break;
        case 19: type = g_103e737c; break;
        case 18: type = g_103e7380; break;
        case 17: type = g_103e7384; break;
        case 20: type = g_103e7388; break;
        case 21: type = g_103e7390; break;
        case 22: type = g_103e738c; break;
        default:
            assert(THIS_FILE, 0x3e4);
        }
        return type;
    }
    // do_type, inlined where the original has it so.
    static __forceinline void Read(tagILMAP *map, tagNODE *node)
    {
        unsigned record = ReadPacked<Site>(map);
        char kind = (char)(record & 0xf);

        if (record & 0x1000) {
            if (Expdat_nodeattrib[node->op] & 0x400)
                node->flags |= 0x800;
        }
        if (node->op == 0x27)
            node->flags |= 0x4000;
        if (kind == 12) {
            node->flags |= 0x1000;
            if (tls_0.module->flags398 & 2)
                tls_0.field_12404 = 1;
            else
                kind = 3;
        }
        unsigned long size = record >> 4 & 0x1f;
        if (kind == 6 && !size)
            size = loread(map);
        if (tls_0.module->hasTypeIndex) {
            switch (node->op) {
            case 0x0f: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17:
            case 0x18: case 0x19: case 0x27: case 0x2c: case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
            case 0x35: case 0x36: case 0x3c: case 0x3e: case 0x40: case 0x41: case 0x55: case 0x5a: case 0x5c:
            case 0x77: case 0x8d: case 0x99: case 0x9a: case 0x9b: case 0xa0: case 0xb9: case 0xbd:
                node->size = ReadGroups<Site>(map);
                break;
            default:
                tiskip(map);
                break;
            }
        }
        if (node->op == 0x27)
            return;
        unsigned align = record >> 9 & 7;
        node->type = Type(kind, size);
        node->align = (unsigned char)align;
        if (record & 0x10000) {
            node->flags |= 0x2000;
            tls_0.field_1240c = 1;
        }
        if (tls_0.module->flags398 & 2) {
            if ((kind == 3 || kind == 4) && size != 8)
                tls_0.field_12414 = 1;
        }
        if (node->type.BaseType() == 6 || node->type.BaseType() == 7)
            node->structSize = size;
    }
    static __forceinline void ReadReal(tagILMAP *map, tagNODE *node)
    {
        const s_realt &tmp = rtread(map);
        s_realt value = tmp;
        node->type = Called::Make(TyFloat, value.precision);
        if (TupleType::EquivType(node->type, g_103e7374)) {
            float narrow;
            if (_FMrt_r4(&value, &narrow) && !tls_0.quiet)
                warning(2, 0x2f4);
            value.value = narrow;
            value.precision = 4;
        } else {
            value.precision = 8;
        }
        node->real = value;
    }
};

// Its marker is in subq_1007d490.cpp. The original calls it in the cases its profile met seldom.
__declspec(noinline) void do_type(tagFUNC *, tagILMAP *map, tagNODE *node)
{
    TypeReader<0>::Read(map, node);
}

// Counts in docs/forced/10128b50.txt are guessed, not measured.
// @ 0x10128b50 forced 0,1,161,47,67,96,180,69,71,72,73,74,75,76,77,78,79,80,81,82,83,84,86~,167,89,90,91,125,162,163,164,185,237,186,223,188,189,190,130,131,114,215,2,3,4,5,6,7,8,28,29,32,33,34,35,36,37,38,39,40,41,42,43,44,45,144,145,46,9,10,11,12,13,14,15,16,192,193,194,195,196,17,18,19,20,21,141,22,23,24,59,177,178,220,187,103,104,168,201,60,113,120,121,122,123,117,49,50,106,170,222,169,181,56,57,128,115,116,118,30,48,157,158,159,160,107,132,119,102,172,173,214,204,205,105,133,134,136,61,62,51,126,127,63,64,150,183,100,101,25,26,55,206,217,110,111,219,154,221,135,151,202,203,98,97,70,124,174,27,66,137,184,52,53,54,149,87,166,88~,146,197,198,147,171,92,140,93,31,99,218,199,179,85,143,68,112,182,207,208,209,129,210,152,58,211,65,165,142,153,155,156,108,175,213,212,176,109,95,216,138,139/224,225,227,226,228,229,230,231,232,233,234,235,236,191,238,239,240,241,200,242,243,244,245,246,247,248,249,250,251,94,252,253,254,255,256,257,258,259,260,261,262,263,264,265,266,268,267,269,148,270,271,272; lines docs/forced/10128b50.txt
tagNODE *__fastcall getattrib(tagILMAP *map, p1opcodes_e op, tagFUNC *func, tagNODE *node)
{
    node->op = op;
    switch (Expdat_ilattrib[op]) {
    case 0:
        break;
    case 1:
        TypeReader<1>::Read(map, node);
        break;
    case 2:
        if (QuestionHasCorsig.value || op != 0x42) {
            node->symbol = LookUp(func->symtab, ReadKey(map));
            if (node->symbol && node->symbol->name && strstr(node->symbol->name, g_10016774))
                func->flags |= 0x8000;
        }
        break;
    case 3:
        node->symbol = symtablook(func->symtab, keyread(map));
        do_type(func, map, node);
        map->cursor += 2;
        break;
    case 4:
        node->symbol = symtablook(func->symtab, keyread(map));
        map->cursor++;
        break;
    case 5:
        do_type(func, map, node);
        map->cursor++;
        break;
    case 6:
        TypeReader<2>::Read(map, node);
        if ((node->type.bits & 0x1f000) == 0x5000)
            {
                const s_realt &tmp = rtread(map);
                s_realt value = tmp;
                node->type = Called::Make(TyFloat, value.precision);
                if (TupleType::EquivType(node->type, g_103e7374)) {
                    float narrow;
                    if (_FMrt_r4(&value, &narrow) && !tls_0.quiet)
                        warning(2, 0x2f4);
                    value.value = narrow;
                    value.precision = 4;
                } else {
                    value.precision = 8;
                }
                node->real = value;
            }
        else if (((unsigned short)node->type.bits & 0xfff) == 8)
            node->number = ReadInt64(map);
        else
            node->number = ReadLong(map);
        break;
    case 7:
        do_type(func, map, node);
        node->symbol = symtablook(func->symtab, keyread(map));
        break;
    case 8:
        node->symbol = symtablook(func->symtab, keyread(map));
        break;
    case 9:
        do_type(func, map, node);
    case 0xa:
        node->kind = cread(map);
        break;
    case 0xb:
        assert(THIS_FILE, 0x125);
    case 0xc:
        node->pragma = ReadShort(map);
        read_pragma_info(map, node);
        break;
    case 0x1c:
        do_type(func, map, node);
        if (!tls_0.module->hasTypeIndex)
            break;
    case 0xd:
        node->number = ReadLong(map);
        break;
    case 0xe:
        do_type(func, map, node);
        node->symbol = symtablook(func->symtab, keyread(map));
        node->second = symtablook(func->symtab, keyread(map));
        break;
    case 0xf:
        shread(map);
        break;
    case 0x11:
        node->number = loread(map);
        break;
    case 0x12:
        do_type(func, map, node);
        node->value = keyread(map);
        break;
    case 0x13:
        do_type(func, map, node);
        node->value = loread(map);
        break;
    case 0x14:
        node->shortNumber = loread(map);
        node->value = loread(map);
        break;
    case 0x15:
        node->label = symtablook(func->symtab, keyread(map));
        node->symbol = symtablook(func->symtab, keyread(map));
        node->value = shread(map);
        break;
    case 0x17: {
        int length = loread(map);
        char *string = getmem(0, length + 1);
        zsread(map, string, length + 1);
        string[length] = 0;
        node->string = string;
        break;
    }
    case 0x18:
        node->symbol = LookUp(func->symtab, ReadKey(map));
        TypeReader<3>::Read(map, node);
        break;
    case 0x19:
        do_type(func, map, node);
        node->kind = cread(map);
        node->size = LongTypeIndex.value ? ReadLong(map) : shread(map);
        break;
    case 0x1a: {
        int count = loread(map);
        if (count > 0) {
            char *p = map->cursor;
            do {
                char c;
                do {
                    c = *p++;
                    map->cursor = p;
                } while (c < 0);
            } while (--count > 0);
        }
        break;
    }
    case 0x1b: {
        node->number = loread(map);
        unsigned long key = keyread(map);
        tagSYMBOL *symbol = symtablook(func->symtab, key);
        if (!symbol) {
            TypeSystem::Builder *builder = TypeSystem::builder.value;
            if (builder->ShouldBuildTypes(tls_0.module))
                symbol = builder->LookUpSymbolInSSRMap(key, tls_0.module);
        }
        node->symbol = symbol;
        break;
    }
    case 0x1d:
        if (BitfieldoptSupported.value)
            node->bitfield = cread(map);
        else
            node->bitfield = 0;
        break;
    default:
        fatal(1, THIS_FILE, 0x20f);
    }
    return node;
}

// Not in the original's file: with one caller only, the link would put EquivType's constant argument into its body, and the
// original passes it.
bool IsDefaultType(const TupleType &type) { return TupleType::EquivType(type, g_103e7378); }
