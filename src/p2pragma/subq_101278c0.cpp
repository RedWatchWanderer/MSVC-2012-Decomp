// build: ltcg /O2 /Ob1 /EHs-c- /GS /Zc:wchar_t-
// read_pragma_info (p2pragma.obj): reads the operands of a pragma from the IL. A string for each pragma says how: one
// character for each operand.
extern "C" void *__cdecl memcpy(void *, const void *, unsigned);

struct tagILMAP {
    char *cur;
};
struct IL_INFO {
    const char *operands;       // 0x00
    int field_4;
};
struct warning_struct { short code, level; };

struct SsrFile {
    SsrFile *next;              // 0x00
    unsigned long key;          // 0x04
    char *name;                 // 0x08
};
struct tagMOD {
    char field_0[0x2c];
    SsrFile *files[127];        // 0x2c
};
struct WarningList {
    int count;                  // 0x00
    unsigned long *keys;        // 0x04
    short *levels;              // 0x08
};
struct tagNODE {
    int op;                     // 0x00
    char field_4[0xc];
    short count;                // 0x10
    char field_12[6];
    union {                     // 0x18
        __int64 number;
        short shortNumber;
        char *string;
        WarningList *list;
    };
    char field_20[8];
    void *data;                 // 0x28
    char kind;                  // 0x2c
};

class ValidateNoWorkerWrite;
template<class T, class Policy> class AccessControlled { public: T value; };
extern AccessControlled<int, ValidateNoWorkerWrite> LinenumbersAre32bit, DeferredDiagnosticPragma;
// The link of this one file puts the thread state at 0x90: the padding brings the members to the original's offsets.
struct ThreadState {
    char field_90[0x850 - 0x90];
    tagMOD *module;             // 0x850
    char field_854[0x1004];
    char string[0xc46c];        // 0x1858
    char *fileName;             // 0xdcc4
};
extern __declspec(thread) ThreadState tls_90;
struct pool_header {
    void *blocks;
    char *next;
    unsigned left;
    char *spare;
    unsigned spareLeft;
};
extern pool_header g_pools[47];

extern const IL_INFO Pragma_attrs[];
enum { WARNINGS = 631 };
extern const int UTC_KNOWN_WARNINGS[WARNINGS];
extern const unsigned short g_10018810[], g_1001a6b8[];
__declspec(noreturn) void assert(const unsigned short *, int);
void read_comment(tagILMAP *, int);

// The address with the assumption the original makes about it: such a read does not share its address with the others.
static __forceinline ThreadState *GetState()
{
    ThreadState *state = &tls_90;
    __assume(state != 0);
    return state;
}

static __forceinline char cread(tagILMAP *map) { return *map->cur++; }

// The readers of ioin.obj, which the original has inlined here.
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

static __forceinline int IsKnownWarning(int code)
{
    int low = 0, high = WARNINGS - 1;
    while (high >= low) {
        int mid = (low + high) / 2;
        if (code < UTC_KNOWN_WARNINGS[mid])
            high = mid - 1;
        else if (code > UTC_KNOWN_WARNINGS[mid])
            low = mid + 1;
        else
            return 1;
    }
    return 0;
}

// The callees up to ReadWarningInfo have their bodies here, as calls (noinline): the whole-program link looks at which
// arguments they read and what they write. All but getmem say what their matched
// texts say (src/ioin, warning_info.cpp).
__declspec(noinline) long loread(tagILMAP *map) { return ReadLong(map); }
__declspec(noinline) unsigned long keyread(tagILMAP *map) { return ReadKey(map); }
__declspec(noinline) short shread(tagILMAP *map) { return ReadShort(map); }
__declspec(noinline) short lsread(tagILMAP *map, char *buf, int)
{
    short n = shread(map);
    int m = n;
    if (m > 0x1020)
        assert(g_1001a6b8, 0x161);
    for (short i = 0; i < m; ++i) {
        char c = *map->cur;
        ++map->cur;
        *buf = c;
        ++buf;
    }
    return n;
}

// Simplified: only the two quick ways of the real getmem (src/memallo/getmem.cpp), not the one that takes a new block;
// the real one also has its pools in the thread state. Tried with the whole real body and with none: the link then does
// not join the ends of cases 0xc, 0x17 and 0x1e, which the original does.
__declspec(noinline) char *getmem(unsigned pool, unsigned size)
{
    pool_header *h = &g_pools[pool];
    size = (size + 7) & ~7u;
    if (size <= h->spareLeft) {
        char *p = h->spare;
        h->spare = p + size;
        h->spareLeft -= size;
        return p;
    }
    if (size <= h->left) {
        char *p = h->next;
        h->next = p + size;
        h->left -= size;
        return p;
    }
    return 0;
}
__declspec(noinline) int __cdecl is_known_warning(int code) { return IsKnownWarning(code); }
__declspec(noinline) int ReadWarningInfo(tagILMAP *map, warning_struct *out, int)
{
    int count = 1;
    while (count < WARNINGS) {
        out->code = shread(map);
        if (out->code == -1)
            return count;
        int code = out->code;
        if (code < 700)
            code += 700;
        if (is_known_warning(code)) {
            out->level = cread(map);
            ++out;
            if (++count >= WARNINGS)
                assert(g_10018810, 0xc5);
        } else {
            ++map->cur;
        }
    }
    return count;
}

// Warnings by level: the level, the first number and the distances to the next ones, up to a zero; level 15 ends the list.
static __forceinline int ReadWarningsByLevel(tagILMAP *map, warning_struct *out)
{
    int count = 1;
    short level;
    while ((level = cread(map)) != 15) {
        long number = (unsigned short)ReadKey(map);
        long distance = 0;
        do {
            number += distance;
            unsigned short code = (unsigned short)(number - 4000);
            if (IsKnownWarning(code)) {
                out->code = code;
                out->level = level;
                ++out;
                if (++count >= WARNINGS)
                    assert(g_10018810, 0xef);
            }
            distance = ReadLong(map);
        } while (distance);
    }
    out->code = -1;
    return count;
}

static __forceinline SsrFile *FindFile(unsigned long key)
{
    unsigned long slot = key % 127;
    SsrFile *file = tls_90.module->files[slot];
    while (file->key != key)
        file = file->next;
    return file;
}

// @ 0x101278c0 forced 0,1,2,3,4,5,6,7,8,9,10,34,42,36,11,12,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,37,43,39,41,33,40~,38,44/45,46,47,35,48,49,50,51,52,13,54,55,53,56,57,58,59,60,61; lines docs/forced/101278c0.txt
void read_pragma_info(tagILMAP *map, tagNODE *node)
{
    warning_struct warnings[WARNINGS];
    const char *operand = Pragma_attrs[node->kind].operands;
    if (!operand)
        return;
    for (; *operand; operand++) {
        int kind = *operand;
        switch (kind) {
        case 0xb: {
            char comment = cread(map);
            read_comment(map, comment);
            break;
        }
        case 0xc: {
            int length = lsread(map, tls_90.string, 0x1000);
            node->string = getmem(0, length + 1);
            tls_90.string[length] = 0;
            memcpy(node->string, tls_90.string, length + 1);
            break;
        }
        case 0xd:
            assert(g_10018810, 0x56);
        case 0xe:
            node->shortNumber = shread(map);
            break;
        case 'l':               // a line number: 16 bits, or as case 0x14
            if (!LinenumbersAre32bit.value) {
                node->number = (unsigned short)shread(map);
                break;
            }
        case 0x14:
            node->number = ReadLong(map);
            break;
        case 's': {
            SsrFile *file = FindFile(ReadKey(map));
            node->data = file;
            GetState()->fileName = file->name;
            node->op = 0x56;
            break;
        }
        case 0x15:
            node->number = ReadShort(map);
            break;
        case 0x16:
            assert(g_10018810, 0x6a);
        case 0x17: {
            int size = ReadWarningInfo(map, warnings, 0) * sizeof(warning_struct);
            node->data = getmem(0, size);
            memcpy(node->data, warnings, size);
            break;
        }
        case 0x1a: {
            node->count = shread(map);
            WarningList *list = (WarningList *)getmem(0, sizeof(WarningList));
            list->keys = (unsigned long *)getmem(0, node->count * sizeof(unsigned long));
            list->levels = (short *)getmem(0, node->count * sizeof(short));
            list->count = node->count;
            node->list = list;
            for (int i = 0; i < node->count; i++) {
                list->keys[i] = keyread(map);
                list->levels[i] = shread(map);
            }
            break;
        }
        case 0x1e: {
            int size = ReadWarningsByLevel(map, warnings) * sizeof(warning_struct);
            node->data = getmem(0, size);
            memcpy(node->data, warnings, size);
            break;
        }
        case 0x1f:
            node->number = loread(map);
            break;
        case 0x1d:
            if (!DeferredDiagnosticPragma.value)
                assert(g_10018810, 0x9c);
            node->number = shread(map);
            break;
        default:
            assert(g_10018810, 0xa2);
        }
    }
}

// A caller of getmem in another object file, src/coff/memallo.cpp. It names a pool that is not 0: without it the link
// would drop that argument.
void *coff_memallo(unsigned size)
{
    return getmem(10, size);
}
