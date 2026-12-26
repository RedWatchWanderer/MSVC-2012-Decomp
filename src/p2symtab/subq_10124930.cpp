// build: ltcg /O2 /GS /Zc:wchar_t-
// readsym (p2symtab.obj): reads one record of the symbol stream of the IL and makes the symbol for it.
template<int Pool, class T> class UTCPoolAllocator;
extern "C" long __cdecl _InterlockedIncrement(long volatile *);
// Minimal std::unordered_map declarations matching MSVC 2012's ABI, with __forceinline on
// iterator/end helpers so c2 keeps them inlined under `counts` without extra stack temporaries.
namespace std {
template<class T1, class T2> struct pair { T1 first; T2 second; };
template<class T> struct hash {};
template<class T> struct equal_to {};
template<class T> struct _List_simple_types { typedef T value_type; };
template<class Val> class _List_val {
public:
    typedef typename Val::value_type value_type;
    struct _Node { _Node *_Next; _Node *_Prev; value_type _Myval; };
};
template<class Mylist> class _List_iterator {
public:
    typedef typename Mylist::value_type value_type;
    typename Mylist::_Node *_Ptr;
    __forceinline _List_iterator() {}
    __forceinline _List_iterator(typename Mylist::_Node *p) : _Ptr(p) {}
    __forceinline bool operator==(const _List_iterator &r) const { return _Ptr == r._Ptr; }
    __forceinline bool operator!=(const _List_iterator &r) const { return _Ptr != r._Ptr; }
    __forceinline value_type *operator->() const { return &_Ptr->_Myval; }
};
template<class K, class H, class Eq> class _Uhash_compare {};
template<class K, class T, class H, class A, bool Multi> class _Umap_traits {
public:
    typedef K key_type;
    typedef pair<const K, T> value_type;
    typedef _List_val<_List_simple_types<value_type> > _Mylist;
};
template<class Traits> class _Hash {
public:
    typedef typename Traits::key_type key_type;
    typedef _List_iterator<typename Traits::_Mylist> iterator;
    typename Traits::_Mylist::_Node *_Myhead;
    __forceinline iterator end() { return iterator(_Myhead); }
    iterator lower_bound(const key_type &);
};
template<class K, class T, class H, class Eq, class A> class unordered_map
    : public _Hash<_Umap_traits<K, T, _Uhash_compare<K, H, Eq>, A, false> > {};
}

// noalias: under /LTCG the original knows memset(&buffer, ...) does not escape buffer.
extern "C" __declspec(noalias) void *__cdecl memset(void *, int, unsigned);
extern "C" void *__cdecl memcpy(void *, const void *, unsigned);
extern "C" __declspec(dllimport) int __cdecl strncmp(const char *, const char *, unsigned);
#pragma function(memset, memcpy)
#pragma intrinsic(_InterlockedIncrement)

struct tagILMAP {
    char *cur;                  // 0x00
    char *start;
    unsigned size;
};
struct tagMOD;
struct tagSYMBOL;
struct tagRICHTYPE;
struct tagCORSIG;
struct tagFUNC;
struct tagILPDB;
struct tagFILEMAPLIST;
struct tagOBJMAPLIST;
struct hashtab;
struct warning_struct { short code, level; };

enum tagSSR_TYPE {              // the kinds of symbols, and of the records that describe them
    SSR_VARIABLE = 1,
    SSR_VARIABLE_2 = 2,         // a variable with a second signature
    SSR_LABEL = 3,
    SSR_FUNCTION = 4,
    SSR_ALIAS = 5,              // a symbol that belongs to another one
    SSR_6 = 6,
    SSR_7 = 7,
    SSR_8 = 8,
    SSR_SEGMENT = 9,
    SSR_MODULE = 0xa,
    SSR_TYPEDEF = 0xb,
    SSR_BLOCK = 0xd,
    SSR_DEFINED_FUNCTION = 0xe,
    SSR_WEAK_FUNCTION = 0x10,
    SSR_FILE = 0x12,
    SSR_WARNINGS = 0x18,
    SSR_PDB = 0x19,
    SSR_UNNAMED_VARIABLE = 0x1a,
    SSR_TYPE_PAIR = 0x1b,
    SSR_DROPPED = 0x20          // nothing is left of the record
};
enum tagMEMPOOL { POOL_0 = 0, POOL_SYMBOLS = 4, POOL_5 = 5, POOL_NAMES = 0x11, POOL_CALL_GRAPH = 0x1e };

typedef std::unordered_map<unsigned, tagRICHTYPE *, std::hash<unsigned>, std::equal_to<unsigned>,
    UTCPoolAllocator<35, std::pair<unsigned, tagRICHTYPE *> > > TypeMap;

struct CallCount {              // how often a function calls another one
    CallCount *next;
    unsigned long callee;       // 0x04, the key
    unsigned short count;       // 0x08
};
struct tagCALLGRAPHNODE {
    tagCALLGRAPHNODE *next;
    tagSYMBOL *symbol;          // 0x04
    char field_8[0xc];
    CallCount *callCounts;      // 0x14
};
#pragma pack(push, 1)
struct initil {
    char field_0[0x10];
    unsigned long owner;        // 0x10, the key of the symbol
};
struct FunctionInfo {           // of a function in a managed module
    char field_0[8];
    tagCORSIG *signature;       // 0x08
    int field_c;
    unsigned long token;        // 0x10
    signed char special;        // 0x14
    char field_15[8];
};
struct tagSYMBOL {
    tagSYMBOL *next;            // 0x00
    char *name;                 // 0x04
    tagMOD *module;             // 0x08
    tagSYMBOL *segment;         // 0x0c
    int field_10;
    int field_14;
    long offset;                // 0x18
    long size;                  // 0x1c
    unsigned flags;             // 0x20
    int field_24;
    unsigned long key;          // 0x28
    unsigned type;              // 0x2c, a type index
    union {
        tagRICHTYPE *richType;  // 0x30
        unsigned functionType;  // 0x30, of a function: an index too
    };
    unsigned char kind;         // 0x34
    char subkind;               // 0x35
    unsigned char field_36_0 : 4;       // 0x36
    unsigned char field_36_4 : 1;
    unsigned char permanent : 1;
    unsigned char field_36_6 : 2;
    initil *init;               // 0x37
    union {
        char *className;        // 0x3b, of a segment
        struct {
            unsigned primitive : 5;
            unsigned storage : 4;
            unsigned field_3b_9 : 1;
            unsigned isImport : 1;      // 0x400
            unsigned field_3b_11 : 4;
            unsigned isDefined : 1;     // 0x8000
            unsigned isWeak : 1;        // 0x10000
            unsigned field_3b_17 : 15;
        };
    };
    union {
        struct {                        // a variable
            unsigned char field_3f_0 : 1;       // 0x3f
            unsigned char linkage : 3;
            unsigned char field_3f_4 : 1;
            unsigned char hasField68 : 1;
            unsigned char field_3f_6 : 1;
            unsigned char field_3f_7 : 1;
            unsigned char field_40_0 : 1;       // 0x40
            unsigned char field_40_1 : 3;
            unsigned char alignment : 4;
            unsigned char field_41;
            unsigned char field_42_0 : 1;       // 0x42
            unsigned char originalAlignment : 4;
            unsigned char explicitAlignment : 1;
            unsigned char field_42_6 : 2;
            char field_43[0xa];
            unsigned long token;        // 0x4d
            char field_51[4];
            tagCORSIG *signature;       // 0x55
            char field_59[6];
            unsigned long field_5f;     // 0x5f
            char scope;                 // 0x63
            char field_64[4];
            long field_68;              // 0x68
            tagCORSIG *secondSignature; // 0x6c
        };
        struct {                        // a label
            int field_3f;
            int number;                 // 0x43
            unsigned short field_47_0 : 1;
            unsigned short field_47_1 : 15;
            char labelScope;            // 0x49; of a block: which kind
        };
        tagSYMBOL *owner;               // 0x3f, of an alias
        struct {                        // a segment
            char field_3f_s[0xd];
            char sectionType;           // 0x4c
            char field_4d[5];
            unsigned long attributes;   // 0x52
        };
        struct {                        // a function
            char field_3f_f;
            unsigned vtableIndex;       // 0x40
            long returnSize;            // 0x44
            int field_48;
            unsigned typeFlags;         // 0x4c
            unsigned long field_50;     // 0x50
            FunctionInfo *info;         // 0x54
            tagCALLGRAPHNODE *node;     // 0x58
            unsigned functionFlags;     // 0x5c
            short ticks;                // 0x60
            short formals;              // 0x62
            long order;                 // 0x64
            long field_68_f;            // 0x68
            char field_6c[0x1c];
            long externalNumber;        // 0x88
            char field_8c[0x12];
            unsigned long nativeToken;  // 0x9e
            char field_a2[0x20];
        };
    };
};
#pragma pack(pop)
struct tagMOD {
    int field_0;
    unsigned short *sourceName; // 0x04
    char field_8[0x24c];
    tagFILEMAPLIST *files;      // 0x254
    tagOBJMAPLIST *objects;     // 0x258
    tagILMAP map;               // 0x25c
    char field_268[0x4c];
    char pchSignature[8];       // 0x2b4
    long field_2bc;             // 0x2bc
    char field_2c0[0x20];
    tagILPDB *pdb;              // 0x2e0
    tagSYMBOL *text;            // 0x2e4
    char field_2e8[0x5c];
    long field_344;             // 0x344
    char field_348[0xc];
    int typedIL;                // 0x354
    int field_358;              // 0x358
    char field_35c[0x2c];
    unsigned field_388_0 : 1;   // 0x388
    unsigned field_388_1 : 1;
    unsigned field_388_2 : 30;
    char field_38c[8];
    unsigned field_394_0 : 15;  // 0x394
    unsigned codeInComdat : 1;
    unsigned field_394_16 : 16;
    unsigned field_398_0 : 1;   // 0x398
    unsigned isManaged : 1;
    unsigned field_398_2 : 30;
    hashtab *typePairs;         // 0x39c
    TypeMap *types;             // 0x3a0
};

struct tagSYMKEYLIST {
    tagSYMKEYLIST *next;
    unsigned long key;
};
struct tagSYMLISTOFKEYS {
    tagSYMLISTOFKEYS *next;
    tagSYMKEYLIST *keys;
    tagSYMBOL *symbol;
};
struct tagSYMINITLIST {
    tagSYMINITLIST *next;
    tagSYMBOL *symbol;
    tagSYMBOL *owner;
};

class ValidateNoWorkerWrite;
class ValidateNoWorkerAccess;
template<class T, class Policy> class AccessControlled { public: T value; };
template<class T> class InterlockedCounter { public: volatile T value; };
extern AccessControlled<int, ValidateNoWorkerWrite> NoCodeGenPass, LongTypeIndex, Ltcg, FcvtcilLoadingPch;
extern AccessControlled<tagSYMBOL *, ValidateNoWorkerWrite> Tls;
extern AccessControlled<tagCALLGRAPHNODE *, ValidateNoWorkerWrite> CGnodes;
extern AccessControlled<tagSYMLISTOFKEYS *, ValidateNoWorkerAccess> InitRefList, InitRefFreeList;
extern AccessControlled<tagSYMKEYLIST *, ValidateNoWorkerAccess> SymKeyFreeList;
extern InterlockedCounter<unsigned long> L2Key;
extern InterlockedCounter<long> ExtNumber;
extern int g_103ea428;                  // the segments have their attributes in the IL
extern int g_103ea434;                  // variables have the keys of what they refer to
extern int g_103ea43c;                  // the precompiled header has a signature
extern int g_103ea440;                  // counts can be longer than 16 bits
extern int g_103ea448;                  // files have a hash
extern tagSYMINITLIST *g_103ea488;      // the symbols that go with another symbol
extern tagSYMINITLIST *g_103ea48c;      // and the free entries of that list
namespace TypeSystem { extern AccessControlled<int, ValidateNoWorkerWrite> sawVirtualFunction; }

struct FESYMMAP {
    void *buckets[0x400];
    int TransferEntry(tagSYMBOL *, unsigned long);
};
struct SymbolPools {
    char field_0[0x3b4];
    tagSYMBOL *freeSymbols[0x24];       // 0x3b4, by kind
    char field_444[0x240];
    tagCALLGRAPHNODE *freeNodes;        // 0x684
    char field_688[0x1c0];
};
struct ThreadState {
    char field_0[8];
    SymbolPools pools;                  // 0x0008
    tagMOD *module;                     // 0x0850
    int field_854;
    FESYMMAP symbols;                   // 0x0858
    char name[0x1020];                  // 0x1858, the name that was read last
    char field_2878[0x1020];
    unsigned short wideName[0x1020];    // 0x3898
    char field_58d8[0x4c];
    tagSYMBOL record;                   // 0x5924, stands for a record that is no symbol
    char field_59e6[0x9d22];
    int labelNumber;                    // 0xf708
    char field_f70c[0x2d00];
    int hasExplicitAlignment;           // 0x1240c
};
__declspec(thread) ThreadState tls_0;

enum { LONGEST_NAME = 0x1020 };

__declspec(noreturn) void assert(const unsigned short *, int);
void __cdecl warning_sz(unsigned, int, ...);
extern const unsigned short g_1002a728[];  // L".tls$" (4-byte aligned in c2.dll .rdata before L"P2")
char *getmem(unsigned pool, unsigned size);
char *pstrdup(const char *, tagMEMPOOL);
template<class T> T *MscListNew(int pool, T **freeList);
hashtab *init_hashtab(int pool, int size, unsigned long (__fastcall *hash)(unsigned long));
void put_hashtab(hashtab *, unsigned long key, unsigned long value);

unsigned long keyread(tagILMAP *);
long loread(tagILMAP *);
short shread(tagILMAP *);
short lsskip(tagILMAP *);
// Real body from src/ioin/skipindex.cpp (0x10198900): under /LTCG, leaves ecx untouched across the call.
__declspec(noinline) void tiskip(tagILMAP *map)
{
    while (*map->cur++ < 0)
        ;
}
__int64 int64read_return(tagILMAP *);
void nread(tagILMAP *, int, char *);
void zsread(tagILMAP *, char *, int);
void zswread(tagILMAP *, unsigned short *, int);

int ssr_sizeof(tagSSR_TYPE);
tagSYMBOL *newsym(tagSSR_TYPE, tagMEMPOOL);
unsigned long SSSetKey(tagSYMBOL *, unsigned long);
unsigned short *SSGetUnameW(tagSYMBOL *);
int SsrFree(tagSYMBOL *);
int SsrMapSectionAttributes(tagSYMBOL *, char **, unsigned long *);
void SsrTryAddEntryPredefinedInfo(tagSYMBOL *);
tagSYMBOL *add_import(tagSYMBOL *);
void getsym(tagILMAP *, tagFUNC *);
void insertfilename(tagSYMBOL *, unsigned char *hash, unsigned char length, unsigned char kind);
void read_015(tagILMAP *, tagSYMBOL *);
void read_024(tagILMAP *, tagSYMBOL *, int);
void read_comment(tagILMAP *, int);
void read_gloil_header(tagILMAP *);
tagCORSIG *ReadCorSig(tagILMAP *, int pool, int direct);
int ReadWarningInfo(tagILMAP *, warning_struct *, int);
void MscProcessWarnings(warning_struct *);
tagSYMBOL *symlook(unsigned long key, tagMOD *);
char *symnames(tagSYMBOL *, char *, int pool);
int to_be_emitted(tagSYMBOL *, int);

void BinHeaderGetIl(tagILMAP *, char *);
tagILPDB *InitializePDB(unsigned short *path, unsigned short *name);
tagILMAP *ModGetILMap(tagILMAP *, tagFILEMAPLIST *, tagOBJMAPLIST *, int);
tagMOD *ModNew(unsigned short *, int);
void ModOpenPch(unsigned short *name, char *signature);
namespace TypeSystem { tagRICHTYPE *GetType(tagMOD *, unsigned); }

// The readers of ioin.obj, which the original has in line in the records it met often.
// Template <int SITE> parameters let each group of inlined call sites carry its own PGO counts.
static __forceinline char cread(tagILMAP *map) { return *map->cur++; }
template<int SITE> static __forceinline unsigned long ReadKey(tagILMAP *map)               // keyread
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
template<int SITE> static __forceinline long ReadLong(tagILMAP *map)                       // loread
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
template<int SITE> static __forceinline short ReadShort(tagILMAP *map)                     // shread
{
    short value = 0;
    char c = cread(map);
    if (c != -128)
        return c;
    ((char *)&value)[0] = cread(map);
    ((char *)&value)[1] = cread(map);
    return value;
}
static __forceinline unsigned long ReadWord(tagILMAP *map)              // always four bytes
{
    unsigned long value = 0;
    ((char *)&value)[0] = cread(map);
    ((char *)&value)[1] = cread(map);
    ((char *)&value)[2] = cread(map);
    ((char *)&value)[3] = cread(map);
    return value;
}
// tiread: written as a while-loop whose initial guard (byte = 0x80) constant-folds away, so the
// emitted loop matches do-while while loop rotation marks the loop for LurClassifyWhile, running
// LurEndUnroll's expression/copy-prop rebuild (without unrolling) that yields the 33 movzx reads.
template<int SITE> static __forceinline unsigned long ReadTypeIndex(tagILMAP *map)         // tiread
{
    unsigned long typeIndex = 0;
    int shift = 0;
    unsigned char byte = 0x80;
    while (byte & 0x80) {
        byte = *map->cur++;
        typeIndex |= (byte & 0x7f) << shift;
        shift += 7;
    }
    return typeIndex;
}
// tiskip: updates map->cur through the hoisted cursor `p` so the caller's outer loop back-edge
// re-enters the inner byte loop without reloading map->cur.
template<int SITE> static __forceinline void SkipTypeIndex(tagILMAP *map, char *&p)        // tiskip
{
    char c;
    do {
        c = *p++;
        map->cur = p;
    } while (c < 0);
}
template<int SITE> static __forceinline unsigned ReadPrimitiveType(tagILMAP *map)          // primtype_read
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
template<int SITE> static __forceinline void ReadString(tagILMAP *map, char *dst, int maxLen)      // zsread
{
    char *limit = dst + maxLen;
    char ch;
    do {
        ch = cread(map);
        *dst = ch;
        if (dst > limit)
            assert(L"f:\\dd\\vctools\\compiler\\utc\\src\\common\\ioin.c", 0x149);
        dst++;
    } while (ch != 0);
}

// The type index of a symbol: one or two bytes in old files, any number in new ones.
template<int SITE> static __forceinline unsigned ReadType(tagILMAP *map) { return LongTypeIndex.value ? loread(map) : shread(map); }
// A list's count.
template<int SITE> static __forceinline unsigned ReadCount(tagILMAP *map) { return g_103ea440 ? loread(map) : (unsigned short)shread(map); }

static __forceinline int KindOf(tagSYMBOL *sym)
{
    int kind = sym->kind;
    __assume(kind >= 0);
    return kind;
}
// Bit-field setters/accessors matching the original's widened/separate operations;
// in ReadTypeAndAlignment, keeping alignment signed and originalAlignment separate also
// avoids assigning ah, which lets c2's Sizeext pass emit all 33 movzx byte reads.
static __forceinline void SetAlignment(tagSYMBOL *sym, int a) { __assume(a >= -1 && a < 16); sym->alignment = a; }
static __forceinline void SetOriginalAlignment(tagSYMBOL *sym, unsigned a) { __assume(a < 16); sym->originalAlignment = a; }
static __forceinline void SetStorage(tagSYMBOL *sym, unsigned s) { __assume(s < 16); sym->storage = s; }
static __forceinline void SetLinkage(tagSYMBOL *sym, int l) { __assume(l >= -128 && l <= 127); sym->linkage = l; }
static __forceinline unsigned LinkageOf(tagSYMBOL *sym) { unsigned l = sym->linkage; __assume(l <= 7); return l; }
// __assume(s != 0) keeps the TLS base pointer in one register across accesses, as in the original.
static __forceinline ThreadState *State() { ThreadState *s = &tls_0; __assume(s != 0); return s; }
static __forceinline void SetPrimitive(tagSYMBOL *sym, unsigned primitive)
{
    __assume(primitive < 32);
    sym->primitive = primitive;
}
// read_015 (p2symtab/read_015.cpp), in line.
template<int SITE> static __forceinline void ReadTypeAndAlignment(tagILMAP *map, tagSYMBOL *sym)
{
    unsigned type = ReadPrimitiveType<1>(map);
    char primitive = type & 31;
    if (primitive & 16) {
        primitive &= ~16;
        sym->field_3f_6 = 1;
    }
    SetPrimitive(sym, primitive);
    if (KindOf(sym) == 1 && (type & 0x40000))
        sym->field_3f_0 = 1;
    if (KindOf(sym) == 1) {
        char alignment = (char)(type >> 9);
        alignment &= 15;
        if (type & 0x10000) {
            sym->explicitAlignment = 1;
            tls_0.hasExplicitAlignment = 1;
        }
        SetAlignment(sym, alignment - 1);
        SetOriginalAlignment(sym, sym->alignment);
    }
}

// SSSetKey (p2symtab-accessors/subq_10120440.cpp), in line. The key is one of the front end's: field_36_4.
template<int SITE> static __forceinline void SetKey(tagSYMBOL *sym, unsigned long key)
{
    if (sym->key != key) {
        if (sym->key && key && sym != &tls_0.record) {
            tls_0.symbols.TransferEntry(sym, key);
            if ((sym->flags & 0x480) && sym->init)
                sym->init->owner = key;
            if (!Ltcg.value || key < L2Key.value)
                sym->field_36_4 = 0;
        }
        sym->key = key;
    }
}

// ssr_sizeof (p2symtab/record_types.cpp), in line for the variables.
template<int SITE> static __forceinline int SizeOf(tagSSR_TYPE type)
{
    switch ((int)type) {
    case 1: case 11: case 26: return 0x68;
    case 2: case 7: return 0x70;
    case 3: return 0x52;
    case 4: return 0x5c;
    case 5: return 0x47;
    case 8: return 0x72;
    case 9: return 0x6b;
    case 13: case 19: return 0;
    case 14: return 0xc2;
    case 16: return 0x60;
    case 33: return 0x3b;
    default: assert(L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\p2symtab.c", 0x107d);
    }
}

static __forceinline FunctionInfo *NewFunctionInfo() { return (FunctionInfo *)getmem(POOL_SYMBOLS, sizeof(FunctionInfo)); }

// The `__assume` keeps the read of the test and the one after it apart: the original loads the head of the list twice.
static __forceinline tagSYMBOL *&FreeSlot(SymbolPools *pools, tagSSR_TYPE kind)
{
    __assume(pools != 0);
    return pools->freeSymbols[kind];
}

// Site 1 reuses the cached TLS pointer from State(); sites 2 and 3 read tls_0.pools directly.
template<int SITE> static __forceinline SymbolPools *PoolsForPop() { return &tls_0.pools; }
template<> static __forceinline SymbolPools *PoolsForPop<1>() { return &State()->pools; }

// newsym (p2symtab/new_sym.cpp), in line. `size` is ssr_sizeof(kind), itself in line at one of the three places.
template<int SITE> static __forceinline tagSYMBOL *NewSymbol(tagSSR_TYPE kind, tagMEMPOOL pool, int size)
{
    int permanent = pool == POOL_SYMBOLS || pool == POOL_5;
    tagSYMBOL *sym;
    if (pool == POOL_SYMBOLS && FreeSlot(&tls_0.pools, kind)) {
        sym = FreeSlot(PoolsForPop<SITE>(), kind);
        FreeSlot(PoolsForPop<SITE>(), kind) = sym->next;
        memset(sym, 0, size);
    } else
        sym = (tagSYMBOL *)getmem(pool, size);
    sym->kind = (unsigned char)kind;
    sym->module = tls_0.module;
    if ((kind == SSR_FUNCTION || kind == SSR_DEFINED_FUNCTION || kind == SSR_WEAK_FUNCTION) && tls_0.module->isManaged)
        sym->info = NewFunctionInfo();
    sym->permanent = permanent;
    return sym;
}

// TypeSystem::GetType (typeSysInterface/get_type.cpp), in line.
static __forceinline tagRICHTYPE *LookUpType(tagMOD *module, unsigned id)
{
    tagRICHTYPE *result = 0;
    TypeMap *types = module->types;
    if (types) {
        TypeMap::iterator it = types->lower_bound(id);
        if (it == types->end())
            result = 0;
        else
            result = it->second;
    }
    return result;
}

// CgAddNode (cg/order.cpp), in line.
static __forceinline tagCALLGRAPHNODE *AddCallGraphNode(tagSYMBOL *symbol)
{
    tagCALLGRAPHNODE *node = MscListNew(POOL_CALL_GRAPH, &tls_0.pools.freeNodes);
    node->symbol = symbol;
    symbol->node = node;
    node->next = CGnodes.value;
    CGnodes.value = node;
    return node;
}

// The symbol that stands for a record without one: it tells the caller which record it was.
static __forceinline tagSYMBOL *Record(tagSSR_TYPE kind)
{
    tagSYMBOL *sym = &tls_0.record;
    sym->kind = (unsigned char)kind;
    return sym;
}

// Counts in docs/forced/10124930.txt are guessed, not measured.
// @ 0x10124930 forced 0,1,158,156,157,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,276,48,49,50,51,52,53,54,55,56,58,59,60,61,62,63,64,65,66,67,68,239,69,70,71,185,159,160,161,162,163,164,165,166,167,168,169,170,171,172,173,174,175,176,177,178,179,180,181,72,73,74,75,76,77,265,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,145,146,147,148,149,150,151,152,153,154,155,186,182,183,184,274,199,200,201,275,315,319,323,311,267,57,202,203,259,214,266,309,242,243,244,245,246,247,248,249,191,189,192,193,209,210,211,212,213,220,221,207,263,264,226,227,229,230,231,232,233,234,235,236,237,238,190,277,278,219,279,280,281,282,283,284,197,198,258,300,301,302,303,94,95,292,293,294,295,296,254,358,359,360,307,308,297,298,299,255,188,310,30,31,241,216,218,204,205,271,272,273,187,260,196,306,225,320,321,322,285,286,287,288,289,290,291,269,339,304,270,206,194,195,257,341,253,228,217,223,224,250,251,340,208,262,305,316,317,318,256,252,240,261,324,325,326,327,328,329,330,331,342,312,332,333,334,335,336,337,338,343,313,344,268,314,215,222,345/346,347,348,349,350,351,352,353,355,354,356,357,361,362,363,364,365,366,367,368,369,370,371,372,373,374,375,376,377,378,379,380,381,382,383,384,385,386,387,388,389,390,391,392,393,394,395,396,397,398,399,400,401,402,403,404,405,406,407,408,409,410,411,412,413,414,415,416,417,418,419,420,421,422,423,424,425,426,427,428,429,430,431,432,433,434,435,436,437,438,439,440; lines docs/forced/10124930.txt
tagSYMBOL *readsym(tagILMAP *map, int inlined, int global, int headerOnly)
{
    tagSSR_TYPE kind = (tagSSR_TYPE)cread(map);
    tagMEMPOOL pool = NoCodeGenPass.value ? POOL_0 : POOL_SYMBOLS;
    tagSYMBOL *sym;

    switch (kind) {
    case SSR_VARIABLE:
    case SSR_VARIABLE_2:
    case SSR_UNNAMED_VARIABLE: {
        tagSYMBOL buffer;
        memset(&buffer, 0, sizeof(buffer));
        unsigned char scope = cread(map);
        buffer.kind = SSR_VARIABLE;
        buffer.permanent = global;
        SetKey<1>(&buffer, ReadKey<1>(map));
        buffer.field_36_4 = 1;
        buffer.module = tls_0.module;
        if (kind == SSR_UNNAMED_VARIABLE) {
            buffer.field_40_0 = 1;
            buffer.subkind = 0x26;
            buffer.name = 0;
            State()->name[0] = 0;
            read_015(map, &buffer);
            buffer.linkage = 1;
            buffer.storage = 4;
        } else {
            buffer.subkind = cread(map);
            ReadString<1>(map, State()->name, LONGEST_NAME);
            ReadTypeAndAlignment<1>(map, &buffer);
            cread(map);
            buffer.scope = scope;
            SetLinkage(&buffer, cread(map));
            buffer.storage = cread(map);
        }
        buffer.size = ReadLong<1>(map);
        buffer.flags = ReadKey<2>(map);
        unsigned storage = buffer.storage;
        if (storage == 7 || storage == 6) {
            buffer.storage = 1;
            buffer.field_3b_9 = 1;
        } else if (storage == 9) {
            buffer.storage = 3;
            buffer.field_3b_9 = 1;
        } else if (storage == 8) {
            buffer.isImport = 1;
            SetStorage(&buffer, 2);
        }
        buffer.segment = (buffer.flags & 0x200) ? symlook(keyread(map), tls_0.module) : 0;
        long typeFlags = 0;
        if (tls_0.module->typedIL)
            typeFlags = ReadLong<2>(map);
        if (typeFlags & 2) {
            if ((keyread(map) & 0xf) == 1)
                tiskip(map);
        }
        if (buffer.flags & 0x1000) {                    // a variable of the thread
            tagSYMBOL *segment = buffer.segment;
            if (!segment) {
                buffer.flags |= 0x200;
                buffer.segment = Tls.value;
            } else if (strncmp(segment->name, ".tls$", 5) != 0) {
                warning_sz(1, 0x31a, State()->name, SSGetUnameW(segment), g_1002a728);
                buffer.segment = Tls.value;
            }
        }
        buffer.type = LongTypeIndex.value ? ReadLong<3>(map) : shread(map);
        buffer.richType = LookUpType(tls_0.module, buffer.type);
        if (buffer.flags & 0x2000000) {
            int direct = global;                        // avoids a /GS shadow copy of `global`
            buffer.signature = ReadCorSig(map, pool, direct);
            if (kind == SSR_VARIABLE_2)
                buffer.secondSignature = ReadCorSig(map, pool, direct);
        }
        if (buffer.flags & 0x200000)
            buffer.token = loread(map);
        if (kind == SSR_VARIABLE_2) {
            long value = loread(map);
            if (value) {
                buffer.hasField68 = 1;
                buffer.field_68 = value;
            }
        }
        if (!inlined || (buffer.kind == 1 && (LinkageOf(&buffer) == 3 || LinkageOf(&buffer) == 1))) {
            if (scope > 0u)
                pool = POOL_0;
        }
        if (State()->name[0]) {
            if (global && Ltcg.value && pool == POOL_SYMBOLS)
                buffer.name = symnames(&buffer, State()->name, POOL_NAMES);
            else
                buffer.name = symnames(&buffer, State()->name, pool);
        }
        sym = NewSymbol<1>(kind, pool, SizeOf<1>(kind));
        memcpy(sym, &buffer, SizeOf<2>(kind));

        int foreign;                                    // its owner is a symbol of another module
        if (sym->flags & 0x400000) {
            tagSYMBOL *owner = symlook(keyread(map), tls_0.module);
            if (owner->flags & 0x20) {
                foreign = owner->module != tls_0.module;
                tagSYMINITLIST *item = MscListNew(POOL_0, &g_103ea48c);
                item->symbol = sym;
                item->owner = owner;
                item->next = g_103ea488;
                g_103ea488 = item;
            } else {
                foreign = 0;
            }
        } else {
            foreign = 0;
        }
        if (g_103ea434 && (sym->flags & 0x80)) {
            unsigned count = ReadCount<1>(map);
            if (count) {
                tagSYMLISTOFKEYS *list;
                if (!global)
                    assert(L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\p2symtab.c", 0x5c9);
                if (!foreign) {
                    list = MscListNew(POOL_0, &InitRefFreeList.value);
                    list->symbol = sym;
                    list->next = InitRefList.value;
                    InitRefList.value = list;
                }
                do {
                    count--;
                    if (!foreign) {
                        unsigned long key = keyread(map);
                        if (shread(map)) {
                            tagSYMKEYLIST *item = MscListNew(POOL_0, &SymKeyFreeList.value);
                            item->key = key;
                            item->next = list->keys;
                            list->keys = item;
                        }
                    } else {
                        keyread(map);
                        shread(map);
                    }
                } while (count);
            }
        }
        if (foreign) {
            sym->segment = 0;
            SsrFree(sym);
            sym = Record(SSR_DROPPED);
        } else if (sym->isImport)
            add_import(sym);
        break;
    }

    case SSR_LABEL: {
        char scope = cread(map);
        if (scope)
            pool = POOL_0;
        sym = NewSymbol<2>(kind, pool, ssr_sizeof(kind));
        sym->kind = SSR_LABEL;
        sym->labelScope = scope;
        SetKey<1>(sym, ReadKey<1>(map));
        sym->field_36_4 = 1;
        sym->subkind = cread(map);
        ReadString<1>(map, State()->name, LONGEST_NAME);
        ReadShort<1>(map);
        sym->field_3f = 0;
        sym->field_47_0 = cread(map) & 4 ? 1 : 0;
        if (State()->name[0])
            sym->name = symnames(sym, State()->name, pool);
        else
            { int n = tls_0.labelNumber; tls_0.labelNumber = n + 1; sym->number = n; }
        break;
    }

    case SSR_FUNCTION:
    case SSR_DEFINED_FUNCTION:
    case SSR_WEAK_FUNCTION: {
        unsigned long key = ReadKey<2>(map);
        char subkind = cread(map);
        sym = NewSymbol<3>(kind, POOL_SYMBOLS, ssr_sizeof(kind));
        sym->kind = SSR_FUNCTION;
        SetKey<1>(sym, key);
        sym->field_36_4 = 1;
        sym->subkind = subkind;
        ReadString<1>(map, State()->name, LONGEST_NAME);
        ReadTypeAndAlignment<2>(map, sym);
        sym->storage = cread(map);
        unsigned storage = sym->storage;
        if (storage == 9 || storage == 7) {
            sym->storage = 5;
            sym->field_3b_9 = 1;
        } else if (storage == 0xa) {
            sym->storage = 4;
            sym->isImport = 1;
        }
        sym->returnSize = ReadLong<2>(map);
        sym->flags = ReadKey<2>(map);
        if (tls_0.module->isManaged)
            sym->info = NewFunctionInfo();
        sym->segment = sym->flags & 0x200 ? symlook(keyread(map), tls_0.module) : tls_0.module->text;

        long typeFlags = 0;
        if (tls_0.module->typedIL) {
            typeFlags = ReadLong<2>(map);
            sym->typeFlags = typeFlags;
        }
        int isVirtual = typeFlags & 1;
        if (isVirtual) {
            sym->vtableIndex = (unsigned)loread(map) >> 3;
            long n = loread(map);
            if (n > 0) {
                char *p = map->cur;
                do {
                    SkipTypeIndex<1>(map, p);
                } while (--n > 0);
            }
        }
        if (typeFlags & 2)
            sym->field_50 = keyread(map);
        if (isVirtual && kind == SSR_DEFINED_FUNCTION)
            TypeSystem::sawVirtualFunction.value = 1;
        if (tls_0.module->field_358) {
            sym->functionType = LongTypeIndex.value ? ReadLong<3>(map) : shread(map);
            sym->type = ReadTypeIndex<1>(map);
        } else
            sym->functionType = sym->type = ReadType<1>(map);
        if (tls_0.module->typedIL) {                    // the arguments of generic types, not used here
            ReadLong<1>(map);
            long types = ReadLong<2>(map);
            for (long i = 0; i < types; i++) {
                loread(map);
                tiskip(map);
                long values = loread(map);
                for (long j = 0; j < values; j++) {
                    loread(map);
                    if (cread(map))
                        lsskip(map);
                    else
                        int64read_return(map);
                }
            }
        }
        if (sym->flags & 0x2000000) {
            int direct = global;                        // avoids a /GS shadow copy of `global`
            sym->info->signature = ReadCorSig(map, pool, direct);
        }
        if (sym->flags & 0x200000) {
            sym->info->special = cread(map);
            sym->info->token = loread(map);
        }
        if (kind == SSR_DEFINED_FUNCTION) {
            sym->isDefined = 1;
            if (sym->flags & 0x200000)
                sym->nativeToken = loread(map);
            sym->order = ReadLong<3>(map);
            sym->field_68_f = ReadLong<3>(map);
            sym->ticks = ReadShort<1>(map);
            sym->functionFlags = ReadKey<2>(map);
            sym->formals = ReadShort<2>(map);
            sym->flags |= tls_0.module->codeInComdat ? 0x20 : 0;
            if (sym->functionFlags & 0x1000) {
                tagCALLGRAPHNODE *node = AddCallGraphNode(sym);
                unsigned n = ReadCount<1>(map);
                while (n--) {
                    unsigned long callee = ReadKey<2>(map);
                    unsigned short calls = ReadShort<1>(map);
                    if (calls) {
                        CallCount *item = (CallCount *)getmem(POOL_CALL_GRAPH, sizeof(CallCount));
                        item->callee = callee;
                        item->count = calls;
                        item->next = node->callCounts;
                        node->callCounts = item;
                    }
                }
            }
            sym->externalNumber = _InterlockedIncrement(&ExtNumber.value);
        } else if (kind == SSR_WEAK_FUNCTION) {
            sym->isWeak = 1;
            sym->functionFlags = keyread(map);
        }
        if (Ltcg.value)
            sym->name = symnames(sym, State()->name, POOL_NAMES);
        else
            sym->name = symnames(sym, State()->name, POOL_SYMBOLS);
        if (sym->isImport)
            add_import(sym);
        SsrTryAddEntryPredefinedInfo(sym);
        break;
    }

    case SSR_ALIAS:
        sym = newsym(kind, POOL_SYMBOLS);
        {
            // Explicit temporary keeps keyread() evaluated before reading tls_0.module.
            unsigned aliasKey = keyread(map);
            sym->owner = symlook(aliasKey, tls_0.module);
        }
        if (sym->owner) {
            SSSetKey(sym, keyread(map));
            sym->field_36_4 = 1;
            sym->size = loread(map);
            sym->subkind = cread(map);
            sym->type = ReadType<1>(map);
            sym->richType = TypeSystem::GetType(tls_0.module, sym->type);
        } else {
            assert(L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\p2symtab.c", 0x72b);
        }
        break;

    case SSR_6:
        return 0;

    case SSR_7: {
        if (cread(map))
            pool = POOL_0;
        sym = newsym(kind, pool);
        SSSetKey(sym, keyread(map));
        sym->field_36_4 = 1;
        zsread(map, State()->name, LONGEST_NAME);
        sym->name = symnames(sym, State()->name, pool);
        read_015(map, sym);
        cread(map);
        sym->size = loread(map);
        sym->storage = cread(map);
        sym->offset = loread(map);
        sym->type = ReadType<1>(map);
        sym->richType = TypeSystem::GetType(tls_0.module, sym->type);
        sym->field_5f = keyread(map);
        long value = loread(map);
        if (value) {
            sym->hasField68 = 1;
            sym->field_68 = value;
        }
        to_be_emitted(sym, global);
        break;
    }

    case SSR_8:
        if (cread(map))
            pool = POOL_0;
        sym = newsym(kind, pool);
        SSSetKey(sym, keyread(map));
        sym->field_36_4 = 1;
        zsread(map, State()->name, LONGEST_NAME);
        if (Ltcg.value && pool == POOL_SYMBOLS)
            pool = POOL_NAMES;
        sym->name = symnames(sym, State()->name, pool);
        sym->type = ReadType<1>(map);
        sym->richType = TypeSystem::GetType(tls_0.module, sym->type);
        read_015(map, sym);
        cread(map);
        sym->size = loread(map);
        read_024(map, sym, 0);
        to_be_emitted(sym, global);
        break;

    case SSR_SEGMENT: {
        unsigned long attributes;
        sym = newsym(kind, POOL_SYMBOLS);
        SSSetKey(sym, keyread(map));
        sym->field_36_4 = 1;
        zsread(map, State()->name, LONGEST_NAME);
        sym->sectionType = cread(map);
        sym->name = symnames(sym, tls_0.name, POOL_SYMBOLS);
        zsread(map, tls_0.name, LONGEST_NAME);
        sym->className = pstrdup(tls_0.name, POOL_SYMBOLS);
        if (g_103ea428)
            sym->attributes = ReadWord(map);
        else
            sym->attributes = 0;
        SsrMapSectionAttributes(sym, 0, &attributes);
        sym->attributes = attributes;
        break;
    }

    case SSR_MODULE:
        {
            // Explicit temporary keeps loread() evaluated before reading tls_0.module.
            long modField = loread(map);
            tls_0.module->field_344 = modField;
        }
        zswread(map, tls_0.wideName, 0x104);
        if (tls_0.wideName[0]) {
            if (g_103ea43c) {
                tls_0.module->field_2bc = loread(map);
                nread(map, sizeof(tls_0.module->pchSignature), tls_0.module->pchSignature);
                ModOpenPch(tls_0.wideName, tls_0.module->pchSignature);
            } else
                ModOpenPch(tls_0.wideName, 0);
        }
        if (!headerOnly) {
            long n = loread(map);
            if (!FcvtcilLoadingPch.value) {
                while (n) {
                    read_comment(map, cread(map));
                    n--;
                }
            }
        }
        return 0;

    case SSR_TYPEDEF:
        if (cread(map))
            pool = POOL_0;
        sym = newsym(kind, pool);
        SSSetKey(sym, keyread(map));
        sym->field_36_4 = 1;
        ReadString<1>(map, State()->name, LONGEST_NAME);
        if (Ltcg.value && pool == POOL_SYMBOLS)
            pool = POOL_NAMES;
        sym->name = symnames(sym, State()->name, pool);
        cread(map);
        sym->type = ReadType<1>(map);
        to_be_emitted(sym, global);
        break;

    case SSR_BLOCK:
        sym = Record(SSR_BLOCK);
        sym->labelScope = cread(map);
        break;

    case SSR_FILE: {
        unsigned char hash[40];
        unsigned char length = 0, hashKind = 0;
        sym = Record(kind);
        SSSetKey(sym, keyread(map));
        sym->field_36_4 = 1;
        zsread(map, State()->name, 0x30a);
        if (g_103ea448) {
            length = cread(map);
            hashKind = cread(map);
            if (length)
                nread(map, length, (char *)hash);
        }
        sym->name = State()->name;
        insertfilename(sym, hash, length, hashKind);
        break;
    }

    case SSR_WARNINGS: {
        // 631 entries matches ReadWarningInfo (src/p2pragma/subq_101278c0.cpp) and the 0xb6c frame.
        warning_struct warnings[631];
        ReadWarningInfo(map, warnings, 631);
        MscProcessWarnings(warnings);
        sym = Record(SSR_WARNINGS);
        break;
    }

    case SSR_PDB: {
        keyread(map);
        zswread(map, tls_0.wideName, 0x104);
        unsigned long flags = ReadWord(map);
        if (flags & 7) {
            tagMOD *module = tls_0.module;
            if (flags & 5)
                module->field_388_1 = 0;
            tls_0.module = ModNew(tls_0.module->sourceName, 0);
            tls_0.module->field_388_0 = 1;
            unsigned b = (unsigned char)flags & 1;
            __assume(b <= 1);
            tls_0.module->field_388_1 = b;
            tls_0.module->pdb = InitializePDB(tls_0.wideName, 0);
            BinHeaderGetIl(ModGetILMap(&tls_0.module->map, tls_0.module->files, tls_0.module->objects, 0), "gl");
            map = ModGetILMap(&tls_0.module->map, tls_0.module->files, tls_0.module->objects, 0);
            read_gloil_header(map);
            getsym(map, 0);
            tls_0.module = module;
            ModGetILMap(&module->map, module->files, module->objects, 0);
        }
        sym = Record(SSR_PDB);
        break;
    }

    case SSR_TYPE_PAIR: {
        unsigned long from = loread(map);
        unsigned long to = loread(map);
        if (!tls_0.module->typePairs)
            tls_0.module->typePairs = init_hashtab(4, 0x7f, 0);
        put_hashtab(tls_0.module->typePairs, from, to);
        sym = Record(SSR_TYPE_PAIR);
        break;
    }

    default:
        assert(L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\p2symtab.c", 0x832);
    }
    return sym;
}
