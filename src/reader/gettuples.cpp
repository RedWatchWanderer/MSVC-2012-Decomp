// build: /O2 /EHs-c-
// RdrGetTuples (reader.obj): reads the expressions of a function from the front end's intermediate language, one node
// at a time, and turns them into tuples. The operands that wait for their operator stand on a stack of tuple lists; the
// end of a statement empties it into the function's list.
// The original has many small functions in line at the places its profile saw run, and calls them at the others. A
// forced profile inlines only __forceinline functions, so the copies in line are written out below.
#include <deque>
#include <unordered_map>
#include <vector>
#include "pool.h"
extern "C" void *__cdecl memset(void *, int, unsigned);
#pragma intrinsic(memset)
extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

enum tagMEMPOOL { MP_HEAP = 0, MP_READER = 8, MP_CONTEXTS = 28 };
enum RDRFUNCTYPE { RDR_NORMAL = 0, RDR_CONSTRUCTOR = 1, RDR_VIRTUAL = 2, RDR_THUNK = 4 };
// Operations of the intermediate language. Names are ours.
enum p1opcodes_e {
    P1_NOP = 0x01, P1_ADD, P1_SUB, P1_MUL, P1_SHL, P1_SHR,
    P1_NEG = 0x08, P1_MOD, P1_XOR, P1_AND, P1_OR, P1_DIV, P1_COMPLEMENT,
    P1_NOT = 0x1a, P1_ANDAND, P1_OROR,
    P1_EQ = 0x1f, P1_NE, P1_LT, P1_LE, P1_GT, P1_GE,
    P1_NAME = 0x26, P1_FIELD, P1_INDEX, P1_LABEL, P1_NOP_2A, P1_NOP_2B, P1_DEREF,
    P1_EXTRACT = 0x30, P1_ASSIGN = 0x32, P1_CONST, P1_CONVERT, P1_POSTINC, P1_POSTDEC, P1_BITFIELD, P1_BRTRUE,
    P1_BRFALSE, P1_GOTO, P1_SWITCH, P1_SWITCH_DEFAULT, P1_SWITCH_CASE, P1_CALL,
    P1_INTRINSIC = 0x40, P1_RETURN, P1_QUESTION, P1_NOP_43, P1_EFFECT,
    P1_ENTRY = 0x46, P1_EXIT, P1_END_OF_EXPR = 0x4b, P1_END_OF_LIST, P1_END = 0x4d, P1_PRAGMA = 0x4f,
    P1_SCOPE_BEGIN = 0x53, P1_SCOPE_END, P1_ARGUMENT, P1_FILE, P1_ARGUMENTS_MARK, P1_ADDRESS = 0x59, P1_TRUNCATE,
    P1_PUSH_STATE = 0x5c, P1_STATE_5D, P1_STATE_5E, P1_STATE_60 = 0x60, P1_STATE_61, P1_STATE_62,
    P1_ZERO = 0x66, P1_INTCONST, P1_ADD_POINTER, P1_ADD_IF_NOT_NULL = 0x77,
    P1_SUB_BASE = 0x8b, P1_EXCEPT_8D = 0x8d, P1_EXCEPT_8E, P1_EXCEPT_8F, P1_EXCEPT_90,
    P1_CONSTRUCTOR = 0x99, P1_VIRTUAL, P1_TEMPORARY, P1_THUNK = 0x9d,
    P1_NO_RETURN_VALUE = 0xa0, P1_TEXT = 0xa2, P1_NAME_VALUE = 0xb9, P1_NAME_BA, P1_CALLEE, P1_OVERFLOW, P1_CALL_BD,
    P1_NONE = 0xff
};
enum { ARITY = 3, ENDS_STATEMENT = 0x1000, NEEDS_POSTLIST = 0x8000 };       // Expdat_nodeattrib
enum { TY_FLOAT = 5, TY_STRUCT = 6, TY_BLOCK = 7 };
enum {
    KIND_SYM = 2, KIND_INTCONST = 7, KIND_BRANCH = 0x11, KIND_EXCEPT = 0x14, KIND_BLOCK = 0x19, KIND_LABEL = 0x1a,
    LEAVES = 0xffe, SYMBOL_LEAVES = 6, MEMREF_LEAVES = 0x60                 // sets of kinds
};

struct tagILMAP { unsigned char *cur; };
struct tagRICHTYPE;
struct tagFUNC;
struct s_realt;
#pragma pack(push, 1)
struct FunctionSignature {
    char field_0[9];
    struct { int field_0; tagRICHTYPE *type; } *result; // 0x09
    int resultCount;                                    // 0x0d
};
#pragma pack(pop)
struct tagRICHTYPE {
    unsigned long id;                                   // 0x00
    unsigned char kind;                                 // 0x04, 7: a pointer
    char field_5[0xb];
    union { tagRICHTYPE *target; FunctionSignature *signature; };   // 0x10
};
class Tuple;

class TupleType {
public:
    unsigned bits;                                      // 0..11: the size, 12..16: the base type
    TupleType() {}
    __forceinline TupleType(const TupleType &other) : bits(other.bits) {}
    __forceinline unsigned BaseType() const { return bits >> 12 & 0x1f; }
    __forceinline unsigned short Size() const { return (unsigned short)(bits & 0xfff); }
    __forceinline bool IsBlock() const { return BaseType() == TY_BLOCK || BaseType() == TY_STRUCT; }
    __forceinline bool IsInteger() const { return (1 << BaseType() & 0x1e) != 0; }
    __forceinline bool IsPointer() const { return BaseType() == 3 || BaseType() == 4; }
};

#pragma pack(push, 1)
struct tagCALLGRAPHNODE {
    char field_0[0xb3];
    unsigned char field_b3;                             // 0xb3, 2: seen already
};
struct tagSYMBOL {
    char field_0[8];
    unsigned short *name;                               // 0x08
    int field_c;                                        // 0x0c
    char field_10[0x10];
    unsigned attributes;                                // 0x20
    char field_24[8];
    unsigned typeId;                                    // 0x2c
    tagRICHTYPE *richType;                              // 0x30
    unsigned char kind;                                 // 0x34
    char field_35[2];
    Tuple *label;                                       // 0x37
    char field_3b[4];
    union {
        int branchCount;                                // 0x3f, of a label
        struct { unsigned char : 1, access : 3, : 4; unsigned char field_40[2], field_42; };
    };
    char field_43[0x15];
    tagCALLGRAPHNODE *node;                             // 0x58
    __forceinline unsigned Access() const { unsigned value = access; __assume(this != 0); return value; }   // the assertion keeps `shr; and 7`
};
#pragma pack(pop)
struct tagSYM {
    TupleType type;                                     // 0x00
    tagSYMBOL *symbol;                                  // 0x04
    unsigned char kind;                                 // 0x08
    unsigned char field_9, field_a, field_b;
    int field_c[3];
    Tuple *definition;                                  // 0x18
    char field_1c[0x1c];
    unsigned field_38;                                  // 0x38
};
struct tagFUNC {
    tagSYMBOL *symbol;                                  // 0x00
    char field_4[0x64];
    int field_68;                                       // 0x68
    char field_6c[0x78];
    unsigned flags_e4, flags_e8;                        // 0xe4
};

// A node of an expression, and the tree that links the nodes.
struct tagILTREE;
struct tagNODE {
    int op;                                             // 0x00
    TupleType type;                                     // 0x04
    unsigned typeId;                                    // 0x08
    unsigned short flags;                               // 0x0c
    unsigned long size;                                 // 0x10
    int field_14;
    union {                                             // 0x18
        __int64 ival;
        int value;
        char *text;
        tagSYMBOL *symbol18;
    };
    int field_20[2];
    tagSYMBOL *sym;                                     // 0x28
    int field_2c;                                       // 0x2c
    unsigned char align;                                // 0x30
    tagILTREE *tree;                                    // 0x34
};
struct tagILTREE {
    int op;                                             // 0x00
    tagILTREE *parent;                                  // 0x04
    tagNODE *node;                                      // 0x08
    tagILTREE *left;                                    // 0x0c
    tagILTREE *right;                                   // 0x10, a list of arguments: a chain of trees of operation 0
};

struct casenode_st {
    casenode_st *next;                                  // 0x00
    __int64 low, high;                                  // 0x08
    Tuple *label;                                       // 0x18
    char field_1c[0x2c];
};
struct Scope { int id; Scope *child, *parent; };
struct ExceptState { int field_0; tagSYMBOL *symbol; int field_8, field_c[4]; };

class Tuple {
    virtual int virtual_function_to_aid_debuggability();
    static void *operator new(unsigned size, tagMEMPOOL pool);
    static void operator delete(void *, tagMEMPOOL) {}
public:
    typedef void (*Insert)(Tuple *, Tuple *);
    Tuple *next;                                        // 0x04
    unsigned long opcode;                               // 0x08
    unsigned char kind, flags, allocationFlags;         // 0x0c
    union {
        unsigned char condition;                        // 0x0f, of a branch
        struct { unsigned char branchCondition : 5, branchInverted : 1; };
    };
    TupleType type;                                     // 0x10
    int field_14;
    Tuple *prev;                                        // 0x18
    union {
        unsigned operandFlags;                          // 0x1c, of a leaf; 0x40: already hangs in an instruction
        struct { unsigned inverted : 1, : 13, resultCondition : 4; };
    };
    union {
        struct { unsigned short line, field_22; };      // 0x20, of an instruction
        tagRICHTYPE *richType;                          // 0x20, of a leaf
    };
    __forceinline Tuple(unsigned char k) : kind(k) {}
    static Tuple *AppendSrc(Tuple *, Tuple *);
    static void AppendSrcMemRefRegs(Tuple *, Tuple *);
    static Tuple *ChangeLeafType(Tuple *, TupleType);
    static int CmpLeafs(Tuple *, Tuple *);
    static Tuple *Copy(Tuple *, tagMEMPOOL);
    static Tuple *CopyList(Tuple *);
    static __int64 FixIval(__int64, TupleType);
    static void Free(Tuple *);
    static void FreeList(Tuple *);
    static Tuple *GetListTail(Tuple *);
    static int HasVolatile(Tuple *);
    static void InsertBefore(Tuple *, Tuple *);
    static void InsertListAfter(Tuple *, Tuple *);
    static void InsertListAfter(Tuple *, Tuple *, Tuple *);
    static Tuple *MakeBlock();
    static Tuple *MakeBranch(unsigned long, unsigned char, Tuple *, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeExcept(unsigned long, TupleType);
    static Tuple *MakeFloatConst(TupleType, s_realt *);
    static Tuple *MakeIntConst(TupleType, __int64);
    static Tuple *MakeLabel(tagSYMBOL *);
    static Tuple *MakePragma(unsigned long);
    static Tuple *MakeTextConst(char *);
    static Tuple *MakeTmpIntrinsic(unsigned long, TupleType, Tuple *, Tuple *, Tuple *, Tuple *, unsigned short, Insert, Tuple *);
    static Tuple *MakeTmpUnary(unsigned long, TupleType, Tuple *, Insert, Tuple *);
    static Tuple *MakeTmpVar(TupleType);
    static Tuple *MakeUnary(unsigned long, TupleType, Tuple *, Tuple *, Insert, Tuple *);
    static Tuple *MakeUserAddr(tagSYMBOL *);
    static void MarkAsManagedPtrType(Tuple *);
    static void Remove(Tuple *, int);
    static void Unlink(Tuple *);
    static Tuple *UseLeaf(Tuple *);
    static __forceinline Tuple *MakeNewLabel(tagSYMBOL *);
};
class SymTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    tagSYM *sym;                                        // 0x24
};
class CodeAddrTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    tagSYMBOL *symbol;                                  // 0x24
    int field_28;
    __forceinline CodeAddrTuple() : Tuple(4) {}
};
class IntConstTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    int field_24;
    __int64 ival;                                       // 0x28
    __forceinline IntConstTuple() : Tuple(KIND_INTCONST) {}
};
class PragmaTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    unsigned char field_24;                             // 0x24
    int scope;                                          // 0x28
    int field_2c;
    __forceinline PragmaTuple() : Tuple(0x16) {}
};
class ExitTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    int field_24;
    tagFUNC *func;                                      // 0x28
    __forceinline ExitTuple() : Tuple(0x18) {}
};
class BranchListTuple {                                 // a tuple too, without the part from 0x10 on
    virtual int virtual_function_to_aid_debuggability();
public:
    BranchListTuple *next;                              // 0x04
    unsigned long opcode;
    unsigned char kind, flags, allocationFlags, condition;
    Tuple *branch;                                      // 0x10
    BranchListTuple *tail;                              // 0x14, in the first one
    int field_18;
    __forceinline BranchListTuple() : kind(0x1c) {}
};
class CondSetterListTuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    CondSetterListTuple *next;                          // 0x04
    unsigned long opcode;
    unsigned char kind, flags, allocationFlags, condition;
    Tuple *setter;                                      // 0x10
};
class LabelTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    int field_24, field_28;
    tagSYMBOL *symbol;                                  // 0x2c
    BranchListTuple *branches;                          // 0x30
    int field_34[3];
    __forceinline LabelTuple() : Tuple(KIND_LABEL) {}
};
class OpTuple : public Tuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    int field_24[3];
    Tuple *src, *dst;                                   // 0x30
    int field_38;
    union {                                             // 0x3c
        CondSetterListTuple *setters;                   // of a branch
        ExceptState *state;                             // of the tuples for exceptions
        Tuple *list;
    };
    __forceinline OpTuple(unsigned char k) : Tuple(k) {}
};
class BranchTuple : public OpTuple {
    virtual int virtual_function_to_aid_debuggability();
public:
    int field_40[2];
    __forceinline BranchTuple() : OpTuple(KIND_BRANCH) {}
};
static __forceinline OpTuple *Op(Tuple *t) { return (OpTuple *)t; }
static __forceinline tagSYM *&SymOf(Tuple *t) { return ((SymTuple *)t)->sym; }
static __forceinline __int64 &ValueOf(Tuple *t) { return ((IntConstTuple *)t)->ival; }

struct tagTUPSTACK {
    tagTUPSTACK *next;                                  // 0x00
    Tuple *head, *tail;                                 // 0x04, the head is an empty block
    unsigned short flags;                               // 0x0c
    Tuple *list;                                        // 0x10
    tagTUPSTACK *prelist, *postlist;                    // 0x14, what comes before and after the statement
};
enum {
    ENTRY_CONDITION = 1, ENTRY_AND = 2,                 // the operand is `&&` or `||`: its label is in `list`
    ENTRY_BITFIELD = 4, ENTRY_UNUSED = 0x20, ENTRY_CHECKED = 0x80, ENTRY_100 = 0x100
};

typedef std::unordered_map<unsigned, tagRICHTYPE *, std::hash<unsigned>, std::equal_to<unsigned>,
    UTCPoolAllocator<35, std::pair<unsigned, tagRICHTYPE *> > > RichTypeTable;
typedef RichTypeTable::_Mybase RichTypeHash;
typedef std::_List_const_iterator<std::_List_val<std::_List_simple_types<std::pair<const unsigned, tagRICHTYPE *> > > > RichTypeIterator;
// The original calls these two at most places.
template<> RichTypeHash::iterator RichTypeHash::lower_bound(const unsigned &);
template<> bool RichTypeIterator::operator!=(const _Myiter &) const;

// The table of the front end's types, by number.
struct RichTypeMap : RichTypeTable {
    typedef RichTypeHash::_Mylist::_Nodeptr Entry;
    __forceinline Entry End() { return this->_List._Myhead; }
    // lower_bound (0x101343b0), in line, with the steps of the one in <xhash>: the end of the bucket is found again for
    // each entry, and the key is compared a second time to choose between two iterators
    struct Where {
        Entry _Ptr;
        __forceinline explicit Where(Entry p) : _Ptr(p) {}
        __forceinline bool operator==(const Where &other) const { return _Ptr == other._Ptr; }
        __forceinline bool operator!=(const Where &other) const { return !(*this == other); }
    };
    __forceinline static unsigned HashBytes(const unsigned char *first, unsigned count)
    {
        unsigned hash = 0x811c9dc5;
        for (unsigned next = 0; next < count; ++next) {
            hash ^= first[next];
            hash *= 0x1000193;
        }
        return hash;
    }
    __forceinline static unsigned Hash(const unsigned &key) { return HashBytes((const unsigned char *)&key, sizeof(key)); }
    __forceinline Where FindEntry(const unsigned &id)
    {
        unsigned bucket = Hash(id) & this->_Mask;
        if (this->_Maxidx <= bucket)
            bucket -= (this->_Mask >> 1) + 1;
        for (Where p(Low(bucket)); p != EndOf(bucket); p._Ptr = p._Ptr->_Next)
            if (Same(p._Ptr->_Myval.first, id))
                return !Same(id, p._Ptr->_Myval.first) ? Where(End()) : Where(p._Ptr);
        return Where(End());
    }
private:
    __forceinline static bool Same(const unsigned &a, const unsigned &b) { return a == b; }
    __forceinline Entry &Low(unsigned bucket) { return this->_Vec._Myfirst[2 * bucket]._Ptr; }
    __forceinline Entry &High(unsigned bucket) { return this->_Vec._Myfirst[2 * bucket + 1]._Ptr; }
    __forceinline Where EndOf(unsigned bucket)
    {
        if (Low(bucket) == End())
            return Where(End());
        return Where(High(bucket)->_Next);
    }
};
struct tagMOD {
    char field_0[0x354];
    int hasRichTypes;                                   // 0x354
    char field_358[0x3e];
    unsigned char flags_396, field_397, flags_398;      // 0x396
    char field_399[7];
    RichTypeMap *types;                                 // 0x3a0
};

struct pool { pool *next; unsigned size; };
struct pool_header { pool *blocks; char *next; unsigned left; char *spare; unsigned spareLeft; };
struct MEMALLO {
    pool_header pools[47];
    static pool *__fastcall GetPool();
};
class ILReader;
struct ReaderState {                                    // offsets and names count from the start of the thread's block
    MEMALLO memory;                                     // 0x08
    char field_3b4[0x6fc - 0x3b4];
    Tuple *freeTuples[0x55];                            // 0x6fc, by size
    tagMOD *module;                                     // 0x850
    char field_854[0xdcb0 - 0x854];
    int field_dcb0;                                     // 0xdcb0
    char field_dcb4[0xdcbc - 0xdcb4];
    int line;                                           // 0xdcbc
    char field_dcc0[0xdce0 - 0xdcc0];
    int field_dce0;                                     // 0xdce0
    char field_dce4[0x1073c - 0xdce4];
    int profiling;                                      // 0x1073c
    char field_10740[0x108bc - 0x10740];
    Scope *scope;                                       // 0x108bc
    int statementScope;                                 // 0x108c0
    unsigned long blockSize;                            // 0x108c4
    Tuple *endLabel;                                    // 0x108c8, of the function
    bool endLabelUsed;                                  // 0x108cc
    char field_108cd[3];
    Tuple *exceptParent, *exceptTail;                   // 0x108d0
    int field_108d8;
    ILReader *reader;                                   // 0x108dc
    tagNODE *node;                                      // 0x108e0
    int constructorOffset;                              // 0x108e4
    tagTUPSTACK *freeStacks;                            // 0x108e8
    casenode_st *cases;                                 // 0x108ec
    char field_108f0[0x1154c - 0x108f0];
    unsigned short *fileName;                           // 0x1154c
    int field_11550;                                    // 0x11550
    char field_11554[0x123f4 - 0x11554];
    int managed;                                        // 0x123f4
};
// Two accessors in line, one for the block and one for the state in it: they bring the function over 10,000 tuples when
// ComputeAddressTaken (0x1010be60) counts them, and it then calls the function too big. Under a profile c2 keeps only the
// address of the thread's slot from there on and loads the block again at each use, as the original does. With one
// accessor the count is about 8,500, and the block's address stays in a register.
struct ThreadBlock { int field_0, field_4; ReaderState state; };
extern __declspec(thread) ThreadBlock tls_0;
static __forceinline ThreadBlock *Block() { ThreadBlock *block = &tls_0; __assume(block != 0); return block; }
static __forceinline ReaderState *State() { ThreadBlock *block = Block(); __assume(block != 0); ReaderState *state = &block->state; __assume(state != 0); return state; }
// The module at work. The original reads it straight from the block in the helpers for types, and through State()
// in the cases themselves.
static __forceinline tagMOD *Module() { return tls_0.state.module; }


class ValidateNoWorkerWrite {};
template<class T, class V> class AccessControlled {
public:
    T value;
    __forceinline operator const T &() const { return value; }
};
extern AccessControlled<int, ValidateNoWorkerWrite> WpaBUPass;
namespace TypeSystem {
    class Builder {
    public:
        int ShouldBuildTypes(tagMOD *);
    };
    extern AccessControlled<Builder *, ValidateNoWorkerWrite> builder;
    extern AccessControlled<int, ValidateNoWorkerWrite> SymbolRichTypesPopulated;
    tagRICHTYPE *GetType(tagMOD *, unsigned);
}

extern const unsigned short Expdat_nodeattrib[];
extern const unsigned char TupCCInverse[];
extern TupleType g_103ea4b0, g_103ea4bc, g_103ea4cc;    // a pointer, int, none
extern TupleType g_103e81d4;                            // the type of a node without one
extern const unsigned short g_1001a718[];               // L"...\\vlines.c"
extern const unsigned short g_1002a820[];               // L"...\\reader.c"
#define VLINES_C g_1001a718
#define READER_C g_1002a820
#define NODE_CPP L"f:\\dd\\vctools\\compiler\\utc\\src\\p2\\node.cpp"

unsigned long MapOpcode(unsigned long);
tagNODE *getattrib(tagILMAP *, p1opcodes_e, tagFUNC *, tagNODE *);
__declspec(noreturn) void assert(const unsigned short *file, int line);
__declspec(noreturn) void __cdecl fatal(int, ...);
int iltype(TupleType);
int InDPStubProcessing();
tagSYMBOL *do_allotemp(tagFUNC *, unsigned long, int, int, int, int);
void GSMakeArrayPad(tagFUNC *);
void ECGAddUnsafeCastInvadingType(tagRICHTYPE *from, tagRICHTYPE *to, int, tagCALLGRAPHNODE *);
Tuple *SwGenSwitch(casenode_st *, Tuple *);
Tuple *PogoSwMakeSwitch(casenode_st *, Tuple *, Tuple *);
void SduMoveTreeBefore(Tuple *, Tuple *);
Tuple *SduRemoveNoEffect(Tuple *, int);
void SduRemoveTree(Tuple *);
Tuple *RdrAddCvts(Tuple **, TupleType, Tuple **);
void RdrAppendPostList(tagTUPSTACK *);
void RdrArgument(tagTUPSTACK *, tagNODE *);
void RdrAssign(tagTUPSTACK **, tagNODE *);
void RdrBinaryOp(tagTUPSTACK **, unsigned long, int);
void RdrCheckLongAddrAux(Tuple *, int);
void RdrCompareOps(tagTUPSTACK **, p1opcodes_e);
void RdrEmitPostList(tagTUPSTACK **, tagNODE *);
void RdrEndOfExpr(tagTUPSTACK *);
void RdrEntry(tagILMAP *, tagFUNC *, tagTUPSTACK **, tagNODE *, RDRFUNCTYPE);
Tuple *RdrExtract(tagTUPSTACK *, TupleType, unsigned long, unsigned short, unsigned char);
void RdrFindDevirtualizationParams(tagNODE *, tagRICHTYPE *&, long &, tagSYMBOL *&);
void RdrFreePostList(tagTUPSTACK *);
void RdrFreePreList(tagTUPSTACK *);
void RdrFreeTupStack(tagTUPSTACK *);
void RdrFunction(tagILMAP *, tagTUPSTACK **, tagNODE *, int, tagFUNC *, int, tagSYMBOL *, int, tagRICHTYPE *, long, tagSYMBOL *);
unsigned char RdrGetCondCode(tagTUPSTACK **);
void RdrInsertPrelist(tagTUPSTACK *);
tagTUPSTACK *RdrNewTupStack();
void RdrOpEq(tagTUPSTACK **, unsigned long, tagNODE *);
void RdrOpEqs(tagTUPSTACK **, tagNODE *);
void RdrOpField(tagTUPSTACK **, tagNODE *);
void RdrOpIndex(tagTUPSTACK **, tagNODE *);
void RdrOpName(tagTUPSTACK **, tagNODE *, tagFUNC *);
void RdrOpPushState(tagTUPSTACK **, tagNODE *);
void RdrOpThunkX(tagILMAP *, tagTUPSTACK **, int, tagFUNC *);
void RdrOverflowcheck(tagTUPSTACK **);
void RdrPreHoistTuples(tagTUPSTACK *, Tuple *);
void RdrQuestionOp(tagTUPSTACK **, Tuple *, tagNODE *, int);
Tuple *RdrRegenTupVal(tagTUPSTACK *);
void RdrRemoveBaseComp(Tuple *);
void RdrReturn(tagFUNC *, tagTUPSTACK **, tagNODE *);
void RdrShortCircuit(tagTUPSTACK **, Tuple *, tagNODE *);
Tuple *RdrTopStackDst(tagTUPSTACK *, int, TupleType);
void RdrTopStackMerge(tagTUPSTACK **, Tuple **, Tuple **, int);
Tuple *RdrTupStackGen(tagTUPSTACK *, Tuple *);
Tuple *RdrTupStackPop(tagTUPSTACK **);
void RdrTupStackPush(tagTUPSTACK **, Tuple *);
void RdrUnaryOp(tagTUPSTACK **, unsigned long);

void RdrPragma(tagFUNC *, tagTUPSTACK **, tagNODE *, Tuple **);

// The library's _Orphan_all, an import here: called through its slot of the import table.
extern void (__thiscall *g_103fc7f8)(const void *);     // of _Container_base0, the vector's base
extern void (__thiscall *g_103fc850)(const void *);     // of _Container_base12, the deque's base
static __forceinline void OrphanAll0(const void *container) { g_103fc7f8(container); }
static __forceinline void OrphanAll12(const void *container) { g_103fc850(container); }

// getmem (0x10128440) for pool 28 and a constant size, as the original has it inline.
template <unsigned Size>
static __forceinline char *GetMem28()
{
    pool_header *h = &State()->memory.pools[28];
    if (Size <= h->spareLeft) {
        char *p = h->spare;
        h->spare = p + Size;
        h->spareLeft -= Size;
        return p;
    }
    if (Size <= h->left) {
        char *p = h->next;
        h->next = p + Size;
        h->left -= Size;
        return p;
    }
    pool *b = MEMALLO::GetPool();
    char *data;                                         // set in each branch, as in the original
    if (0xff8 - Size >= h->left) {
        // the new block has more room left than the current one: it becomes the current one
        b->next = h->blocks;
        h->blocks = b;
        h->spareLeft = h->left;
        h->spare = h->next;
        data = (char *)(b + 1);
        h->next = data;
        h->left = b->size - Size;
        memset(data, 0, b->size & ~3u);
        h->next += Size;
        return data;
    }
    b->next = h->blocks->next;
    h->blocks->next = b;
    h->spareLeft = b->size - Size;
    data = (char *)(b + 1);
    memset(data, 0, b->size & ~3u);
    h->spare = data + Size;
    return data;
}

typedef std::vector<tagILTREE *, UTCPoolAllocator<28, tagILTREE *> > TreeVector;
typedef std::deque<tagNODE *, UTCPoolAllocator<28, tagNODE *> > NodeDeque;

// The original keeps these calls out of line.
template<> void NodeDeque::_Growmap(size_type _Count);
template<> void TreeVector::_Reserve(size_type _Count);
template<> bool TreeVector::empty() const;
template<> __declspec(noreturn) void TreeVector::_Xlen() const;

// The part of the pool allocator without the pool's number: see RdrReadNextILExpression.
template <class T> struct UTCPoolAllocatorBase {
    __forceinline UTCPoolAllocatorBase() {}
    template <class U> static __declspec(noinline) void __stdcall construct(T *const p, U &&value) { new ((void *)p) T(std::forward<U>(value)); }
};

// The library's vector functions, the inlined ones.
struct TreeStack : TreeVector {
    typedef UTCPoolAllocatorBase<tagILTREE *> Allocator;
    enum { MAX_SIZE = 0x3fffffff };     // max_size()

    __forceinline void Construct(tagILTREE **p, tagILTREE *const &value)
    {
        if (p != 0)         // placement new's test
            *p = value;
    }
    __forceinline tagILTREE **MoveRange(tagILTREE **first, tagILTREE **last, tagILTREE **dest)
    {
        for (; first != last; ++dest, ++first)
            Construct(dest, *first);
        return dest;
    }
    __forceinline void ReallocateInline(size_type count)
    {
        tagILTREE **data = (tagILTREE **)getmem(28, count * sizeof(tagILTREE *));
        MoveRange(this->_Myfirst, this->_Mylast, data);
        size_type size = this->_Mylast - this->_Myfirst;
        OrphanAll0(this);
        this->_Myend = data + count;
        this->_Mylast = data + size;
        this->_Myfirst = data;
    }
    // by half, or to `count` at least
    __forceinline size_type GrowToInline(size_type count)
    {
        size_type capacity = this->_Myend - this->_Myfirst;
        capacity = MAX_SIZE - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < count)
            capacity = count;
        return capacity;
    }
    __forceinline void ReserveInline(size_type count)
    {
        if ((size_type)(this->_Myend - this->_Mylast) < count) {
            if (MAX_SIZE - (size_type)(this->_Mylast - this->_Myfirst) < count)
                this->_Xlen();
            ReallocateInline(GrowToInline(this->_Mylast - this->_Myfirst + count));
        }
    }
    __forceinline bool Inside(tagILTREE *const *p) { return p < this->_Mylast && this->_Myfirst <= p; }
    // push_back with _Reserve called
    __forceinline void PushBackCall(tagILTREE *const &value)
    {
        if (Inside(&value)) {
            size_type i = &value - this->_Myfirst;
            if (this->_Mylast == this->_Myend)
                this->_Reserve(1);
            Allocator().construct(this->_Mylast, this->_Myfirst[i]);
            ++this->_Mylast;
        } else {
            if (this->_Mylast == this->_Myend)
                this->_Reserve(1);
            Construct(this->_Mylast, value);
            ++this->_Mylast;
        }
    }
    // push_back with the _Reserve of the path that ran in line
    __forceinline void PushBackInline(tagILTREE *const &value)
    {
        if (Inside(&value)) {
            size_type i = &value - this->_Myfirst;
            if (this->_Mylast == this->_Myend)
                this->_Reserve(1);
            Allocator().construct(this->_Mylast, this->_Myfirst[i]);
            ++this->_Mylast;
        } else {
            if (this->_Mylast == this->_Myend)
                ReserveInline(1);
            Construct(this->_Mylast, value);
            ++this->_Mylast;
        }
    }
    __forceinline void PopBack()
    {
        tagILTREE **last = this->_Mylast;
        if (this->_Myfirst != last)
            this->_Mylast = last - 1;
    }
    // pop_back on a path that never ran: empty() is a call there
    __forceinline void PopBackCold()
    {
        if (!this->empty())
            --this->_Mylast;
    }
    __forceinline void Clear()
    {
        OrphanAll0(this);
        this->_Mylast = this->_Myfirst;
    }
};

// An iterator of the deque knows its container through the container's proxy block.
struct IteratorBase {
    std::_Container_proxy *proxy;
    void *nextIterator;
    __forceinline IteratorBase() : proxy(0), nextIterator(0) {}
    __forceinline IteratorBase(const IteratorBase &other) : proxy(0), nextIterator(0) { *this = other; }
    __forceinline IteratorBase &operator=(const IteratorBase &other)
    {
        if (proxy == other.proxy) {
        } else if (other.proxy) {
            Adopt(other.proxy->_Mycont);
        } else {
            std::_Lockit lock(3);                       // _Orphan_me() does nothing in a release build
        }
        return *this;
    }
    __forceinline void Adopt(const std::_Container_base12 *container)
    {
        if (!container) {
            std::_Lockit lock(3);                       // _Orphan_me() does nothing in a release build
        } else {
            proxy = container->_Myproxy;
        }
    }
    __forceinline const std::_Container_base12 *Container() const { return proxy ? proxy->_Mycont : 0; }
};

// The deque's functions: blocks of 4 nodes.
struct NodeQueue : NodeDeque {
    __forceinline void PushFront(tagNODE *const &value)
    {
        OrphanAll12(this);
        if (this->_Myoff % 4 == 0 && this->_Mapsize <= (this->_Mysize + 4) / 4)
            this->_Growmap(1);
        this->_Myoff &= this->_Mapsize * 4 - 1;
        size_type offset = this->_Myoff != 0 ? this->_Myoff : this->_Mapsize * 4;
        size_type block = (--offset / 4) & (this->_Mapsize - 1);
        if (this->_Map[block] == 0) {
            tagNODE **cells = (tagNODE **)getmem(28, 4 * sizeof(tagNODE *));
            this->_Map[block] = cells;
        }
        tagNODE **place = this->_Map[block] + offset % 4;
        if (place != 0)     // placement new's test
            *place = value;
        this->_Myoff = offset;
        ++this->_Mysize;
    }
    struct Iterator : IteratorBase {
        unsigned offset;
        __forceinline Iterator(unsigned at, const NodeQueue *owner) { Adopt(owner); offset = at; }
        __forceinline Iterator(const Iterator &other) : IteratorBase(other), offset(other.offset) {}
        __forceinline Iterator operator-(int count) const
        {
            Iterator moved = *this;
            return moved -= count;
        }
        __forceinline Iterator &operator-=(int count) { offset -= count; return *this; }
        __forceinline tagNODE *&operator*() const
        {
            const NodeQueue *owner = (const NodeQueue *)Container();
            unsigned size = owner->_Mapsize;
            _ReadWriteBarrier();        // a guess: the original reads the size before it works out the block
            unsigned at = offset;
            unsigned block = at / 4;
            __assume(block < 0x40000000);
            block = (size - 1) & block;
            return owner->_Map[block][at % 4];
        }
    };
    __forceinline bool Empty() const { return this->_Mysize == 0; }
    __forceinline tagNODE *&Back() { return *(Iterator(this->_Myoff + this->_Mysize, this) - 1); }
    __forceinline void PopBack()
    {
        if (!Empty() && --this->_Mysize == 0)
            this->_Myoff = 0;
    }
};

class ILReader {
    TreeStack stack;                                    // 0x00
    NodeQueue nodes;                                    // 0x0c, those of the expression that are not used yet
    tagFUNC *func;                                      // 0x20
    bool atEnd;                                         // 0x24
    tagILMAP *il;                                       // 0x28

    __forceinline tagNODE *ReadNode()
    {
        tagNODE *node = (tagNODE *)GetMem28<sizeof(tagNODE)>();
        if (atEnd)
            return 0;
        unsigned char op = *il->cur++;
        if (op == P1_NONE)
            fatal(1, NODE_CPP, 0x82);
        if (op == P1_END) {
            atEnd = true;
            return 0;
        }
        node->flags = 0;
        node->type = g_103e81d4;
        return getattrib(il, (p1opcodes_e)op, func, node);
    }
    // The tree is passed by value: each push has a copy of its own in memory, whose address the vector gets.
    __forceinline void Push(tagILTREE *tree) { stack.PushBackCall(tree); }
    __forceinline void PushLeaf(tagILTREE *tree) { stack.PushBackInline(tree); }
    __forceinline tagILTREE *Pop()
    {
        tagILTREE *tree = *(stack._Mylast - 1);
        stack.PopBack();
        return tree;
    }
    __forceinline void PopCold() { stack.PopBackCold(); }
    tagILTREE *RdrReadNextILExpression();
    // RdrReadNextILExpression (0x101285c0, node.obj), in line; the arguments of a call are read by the function itself.
    __forceinline tagILTREE *ReadExpression()
    {
        tagILTREE *tree;
        do {
            tagNODE *node = ReadNode();
            nodes.PushFront(node);
            tree = (tagILTREE *)GetMem28<0x18>();       // sizeof(tagILTREE), rounded up to 8 as getmem does
            node->tree = tree;
            tree->node = node;
            tree->op = node->op;
            if (tree->op == P1_SWITCH_DEFAULT)          // these two drop the tree on top of the stack first
                PopCold();
            if (tree->op == P1_SWITCH_CASE)
                PopCold();
            switch (Expdat_nodeattrib[tree->op] & ARITY) {      // the number of operands; 3 for a call
            case 0:
                tree->right = Pop();
                tree->right->parent = tree;
                tree->left = Pop();
                tree->left->parent = tree;
                Push(tree);
                break;
            case 1:
                tree->left = Pop();
                tree->left->parent = tree;
                Push(tree);
                break;
            case 2:
                PushLeaf(tree);
                break;
            case 3: {
                tree->left = Pop();
                tree->left->parent = tree;
                // the arguments stand between a mark and the end of the call
                tagILTREE *mark = (tagILTREE *)GetMem28<0x18>();
                mark->op = P1_ARGUMENTS_MARK;
                Push(mark);
                tagILTREE *end = RdrReadNextILExpression();
                if (end->op != P1_END_OF_LIST)
                    fatal(1, NODE_CPP, 0xe5);
                Push(end);
                tagILTREE *arg;
                for (arg = Pop(); arg != 0; arg = Pop()) {
                    arg->parent = tree;
                    if (arg->op == P1_ARGUMENTS_MARK)
                        break;
                    tagILTREE *cell = (tagILTREE *)GetMem28<0x18>();
                    cell->right = arg;
                    cell->left = tree->right;
                    tree->right = cell;
                }
                if (!arg)
                    fatal(1, NODE_CPP, 0xfa);
                Push(tree);
                break;
            }
            default:
                fatal(1, NODE_CPP, 0xff);
            }
        } while (tree->node->op != P1_END_OF_EXPR && !(Expdat_nodeattrib[tree->node->op] & ENDS_STATEMENT));
        return Pop();
    }
public:
    __forceinline tagNODE *Next()
    {
        if (nodes.Empty()) {
            stack.Clear();
            ReadExpression();
        }
        tagNODE *node = nodes.Back();
        nodes.PopBack();
        return node;
    }
};

// Placement new; the one of <new> would be a call at the places the profile never saw.
struct Place {
    void *p;
    __forceinline explicit Place(void *where) : p(where) {}
};
static __forceinline void *__cdecl operator new(unsigned, Place place) { return place.p; }
static __forceinline void __cdecl operator delete(void *, Place) {}

template<class T> static __forceinline T *AllocateTuple()
{
    Tuple *p = State()->freeTuples[sizeof(T)];
    if (p) {
        State()->freeTuples[sizeof(T)] = p->next;
        memset(p, 0, sizeof(T));
    } else {
        p = (Tuple *)getmem(MP_HEAP, sizeof(T));
    }
    __assume(p != 0);
    p->allocationFlags |= 1;
    return ::new(Place(p)) T;
}
// A copy of the type: the original has one in memory.
static __forceinline void SetType(Tuple *t, TupleType type) { t->type = type; }
static __forceinline unsigned short CurrentLine()
{
    unsigned short line = State()->line;
    return line;
}
static __forceinline Tuple *NewIntConst(const TupleType &type)
{
    IntConstTuple *t = AllocateTuple<IntConstTuple>();
    t->opcode = 0x4f7;
    SetType(t, type);
    return t;
}
// Tuple::FixIval in line; the type by value: the original has a second copy of it in memory.
static __forceinline __int64 FixValue(__int64 value, TupleType type)
{
    int shift = (8 - (type.bits & 0xfff)) * 8;
    unsigned base = type.BaseType();
    if (base == 2 || base == 4)
        return value & (~0ULL >> shift);
    return (value << shift) >> shift;
}
// Tuple::MakeIntConst (0x100ae7a0)
static __forceinline Tuple *MakeIntConst(TupleType type, __int64 value)
{
    Tuple *t = NewIntConst(type);
    ValueOf(t) = FixValue(value, type);
    return t;
}
static __forceinline Tuple *MakeIntConstCall(TupleType type, __int64 value)
{
    Tuple *t = NewIntConst(type);
    ValueOf(t) = Tuple::FixIval(value, type);
    return t;
}
static __forceinline PragmaTuple *MakePragma(unsigned long opcode)
{
    PragmaTuple *t = AllocateTuple<PragmaTuple>();
    t->opcode = opcode;
    t->line = 0;
    return t;
}
static __forceinline Tuple *MakeExit(tagFUNC *func)
{
    ExitTuple *t = AllocateTuple<ExitTuple>();
    t->opcode = 0x593;
    t->func = func;
    t->line = CurrentLine();
    return t;
}
// The symbol of a node. The __assume makes the compiler read it again at each use, as the original does.
static __forceinline tagSYMBOL *SymbolOf(tagNODE *node)
{
    tagSYMBOL *&sym = node->sym;
    __assume(&sym != 0);
    return sym;
}
static __forceinline Tuple *MakeLabel(tagSYMBOL *sym)
{
    LabelTuple *t = AllocateTuple<LabelTuple>();
    t->symbol = sym;
    t->opcode = 0x590;
    sym->label = t;
    t->line = 0;
    return t;
}
__forceinline Tuple *Tuple::MakeNewLabel(tagSYMBOL *sym)
{
    LabelTuple *t = new(MP_HEAP) LabelTuple;
    t->opcode = MapOpcode(0x590);
    t->symbol = sym;
    sym->label = t;
    t->line = 0;
    return t;
}
static __forceinline void AddToBranchList(LabelTuple *label, Tuple *branch)
{
    BranchListTuple *node = AllocateTuple<BranchListTuple>();
    node->branch = branch;
    if (label->branches)
        label->branches->tail->next = node;
    else
        label->branches = node;
    label->branches->tail = node;
    ++label->symbol->branchCount;
}
static __forceinline Tuple *MakeLabelRef(LabelTuple *label, int count)
{
    CodeAddrTuple *t = AllocateTuple<CodeAddrTuple>();
    t->opcode = 0x506;
    t->symbol = label->symbol;
    // (Not volatile, though the original stores the count back even where 0 is added: one volatile access anywhere in the
    // function keeps the lookups' keys from sharing a stack slot, and they share one in the original.)
    label->symbol->branchCount += count;
    return t;
}
// Whether the kind is one of a set, as the mask itself (docs/codegen.md)
static __forceinline int IsKind(unsigned char kind, int kinds)
{
    int mask = 1 << kind & kinds;
    if (!mask)
        return 0;
    return mask;
}
static __forceinline void AppendMemRefRegs(Tuple *t, Tuple *leaf)
{
    for (; leaf; leaf = leaf->next)
        if (IsKind(leaf->kind, MEMREF_LEAVES) && !(leaf->operandFlags & 0x8000))
            Tuple::AppendSrcMemRefRegs(t, leaf);
}
// Tuple::MakeBranch (0x10111740) without a condition
static __forceinline Tuple *MakeJump(Tuple *label)
{
    BranchTuple *branch = AllocateTuple<BranchTuple>();
    branch->flags |= 1;
    branch->opcode = 0x547;
    branch->branchCondition = 0;
    if (label->kind == KIND_LABEL) {
        AddToBranchList((LabelTuple *)label, branch);
        label = MakeLabelRef((LabelTuple *)label, 0);
    }
    branch->src = Tuple::UseLeaf(label);
    AppendMemRefRegs(branch, branch->src);
    AppendMemRefRegs(branch, branch->dst);
    branch->line = CurrentLine();
    return branch;
}

// Tuple::InsertListAfter's body
static __forceinline void LinkListAfter(Tuple *where, Tuple *list)
{
    Tuple *after = where->next;
    where->next = list;
    list->prev = where;
    if (!after)
        return;
    Tuple *tail = list;
    for (;;) {                                          // `while (next = tail->next)` would be turned around
        Tuple *next = tail->next;
        if (!next)
            break;
        tail = next;
    }
    tail->next = after;
    after->prev = tail;
}
static __forceinline void AppendListCall(tagTUPSTACK *entry, Tuple *list)
{
    Tuple::InsertListAfter(entry->tail, list, 0);
    entry->tail = list;
}
static __forceinline void SwapTop(tagTUPSTACK **stack)
{
    tagTUPSTACK *top = *stack;
    *stack = top->next;
    top->next = (*stack)->next;
    (*stack)->next = top;
}
// RdrNewTupStack (0x100be320)
static __forceinline tagTUPSTACK *NewStack()
{
    tagTUPSTACK *s;
    if (State()->freeStacks) {
        s = State()->freeStacks;
        State()->freeStacks = s->next;
        Tuple *head = s->head;
        memset(s, 0, sizeof(*s));
        s->head = s->tail = head;
    } else {
        s = (tagTUPSTACK *)getmem(MP_READER, sizeof(tagTUPSTACK));
        s->head = s->tail = Tuple::MakeBlock();
    }
    return s;
}
static __forceinline void PushEntry(tagTUPSTACK **stack, tagTUPSTACK *s, Tuple *list)
{
    LinkListAfter(s->tail, list);
    for (;;) {
        Tuple *next = list->next;
        if (!next)
            break;
        list = next;
    }
    s->tail = list;
    s->next = *stack;
    *stack = s;
}
// RdrTupStackPush (0x1008ca20), and the same with RdrNewTupStack called
static __forceinline void Push(tagTUPSTACK **stack, Tuple *list) { PushEntry(stack, NewStack(), list); }
static __forceinline void PushNew(tagTUPSTACK **stack, Tuple *list) { PushEntry(stack, RdrNewTupStack(), list); }
// RdrTupStackPop (0x10113740)
static __forceinline void Drop(tagTUPSTACK **stack)
{
    tagTUPSTACK *s = *stack;
    Tuple *list = s->head->next;
    if (list)
        list->prev = 0;
    *stack = s->next;
    if (s->list)
        Tuple::FreeList(s->list);
    s->head->next = 0;
    s->tail = s->head;
    s->next = State()->freeStacks;
    State()->freeStacks = s;
}
// RdrTupStackGen (0x101137d0): puts the entry's tuples behind `where`; the last of them comes back.
static __forceinline Tuple *Generate(tagTUPSTACK *s, Tuple *where)
{
    if (s->flags & ENTRY_UNUSED) {
        SduRemoveTree(s->tail);
        s->tail = Tuple::GetListTail(s->head);
    } else {
        Tuple *tail = SduRemoveNoEffect(s->tail, 0);
        if ((tail->flags & 1) && tail->opcode == 0x54e) {
            unsigned char kind = tail->prev->kind;
            if (IsKind(kind, LEAVES) && kind == 6)
                SduRemoveNoEffect(tail->prev, 0);
        }
        s->tail = tail;
    }
    if (s->head->next) {
        // In variables, and the __assume, because the original reads the head once for this
        Tuple *head = s->head;
        Tuple *first = head->next;
        __assume(head != 0);
        LinkListAfter(where, first);
        where = s->tail;
        s->head->next = 0;
        s->tail = s->head;
    }
    return where;
}

// The value a tuple stands for: a leaf itself, or the result of an instruction.
static __forceinline Tuple *Result(Tuple *t) { return IsKind(t->kind, LEAVES) ? t : Op(t)->dst; }

// The module, read again: the original does not keep it from the test for rich types.
static __forceinline tagMOD *ModuleAgain()
{
    tagMOD *&module = tls_0.state.module;
    __assume(&module != 0);
    return module;
}
// The rich type of a node, from the module's table.
static __forceinline tagRICHTYPE *FindRichType(unsigned id)
{
    tagRICHTYPE *type = 0;
    RichTypeMap *types = ModuleAgain()->types;
    if (types) {
        RichTypeHash::iterator it = types->lower_bound(id);
        if (it._Ptr != types->End())
            type = it._Ptr->_Myval.second;
        else
            type = 0;
    }
    return type;
}
// The same with the comparison of the iterators called
static __forceinline tagRICHTYPE *FindRichTypeCold(unsigned id)
{
    tagRICHTYPE *type;
    RichTypeMap *types = State()->module->types;
    if (types) {
        RichTypeHash::iterator it = types->lower_bound(id);
        RichTypeHash::iterator last;
        last._Ptr = types->End();
        if (it != last)
            type = it._Ptr->_Myval.second;
        else
            type = 0;
    } else {
        type = 0;
    }
    return type;
}
// and with everything in line
static __forceinline tagRICHTYPE *FindRichTypeInline(unsigned id)
{
    tagRICHTYPE *type = 0;
    RichTypeMap *types = ModuleAgain()->types;
    if (types) {
        RichTypeMap::Where it = types->FindEntry(id);
        if (it._Ptr != types->End())
            type = it._Ptr->_Myval.second;
        else
            type = 0;
    }
    return type;
}
// Of a call through a pointer, the type is what the function returns.
static __forceinline tagRICHTYPE *NodeType(tagNODE *node, tagRICHTYPE *type)
{
    if (type && node->op == P1_CALL_BD) {
        if (type->kind == 7)
            type = type->target;
        FunctionSignature *signature = type->signature;
        auto *result = signature->result;
        type = signature->resultCount == 1 ? result->type : 0;
    }
    return type;
}
static __forceinline void SetRichType(tagTUPSTACK *s, tagNODE *node)
{
    if (Module()->hasRichTypes) {
        Tuple *leaf = Result(s->tail);
        leaf->richType = NodeType(node, FindRichType(node->typeId));
    }
}
static __forceinline void SetRichTypeInline(tagTUPSTACK *s, tagNODE *node)
{
    if (Module()->hasRichTypes) {
        Tuple *leaf = Result(s->tail);
        leaf->richType = NodeType(node, FindRichTypeInline(node->typeId));
    }
}
// Tells the call graph about a conversion between types that a virtual call may go through.
static __forceinline void RecordUnsafeCast(tagFUNC *func, tagNODE *node)
{
    if (!ModuleAgain()->hasRichTypes)
        return;
    int local = 0;
    tagNODE *from = node->tree->left->node;
    int op = from->op;
    if (op == P1_NAME_VALUE && from->sym && from->sym->kind == 1 && from->sym->Access() == 3)
        local = 1;
    tagRICHTYPE *target = TypeSystem::GetType(ModuleAgain(), node->typeId);
    tagRICHTYPE *source = TypeSystem::GetType(Module(), from->typeId);
    if ((op == P1_NAME || op == P1_NAME_BA) && !source && TypeSystem::SymbolRichTypesPopulated && from->sym)
        source = from->sym->richType;
    if (source && target)
        ECGAddUnsafeCastInvadingType(source, target, local, func->symbol->node);
}

// The value the address on top of the stack points at
static __forceinline void Dereference(tagTUPSTACK *s, TupleType type, int flags)
{
    Tuple *value = RdrTopStackDst(s, 0, type);
    if (((value->flags & 0x80) || (IsKind(value->kind, SYMBOL_LEAVES) && (SymOf(value)->field_a & 0x40))) && !(flags & 0x1000)) {
        s->tail = Tuple::MakeTmpUnary(0x50f, type, value, Tuple::InsertListAfter, s->tail);
        value = Op(s->tail)->dst;
    } else {
        RdrAddCvts(&value, type, &s->tail);
    }
    if (!(value->operandFlags & 0x40)) {
        LinkListAfter(s->tail, value);
        s->tail = value;
    }
}

// A branch that depends on a condition
static __forceinline bool IsConditional(Tuple *t)
{
    if (t->kind != KIND_BRANCH)
        return false;
    if (Op(t)->setters || t->opcode == 0x54d)
        return true;
    return t->opcode > 0x5bb && t->opcode < 0x71d && t->opcode != 0x627 && t->opcode != 0x63f && t->opcode != 0x6ae
        && t->opcode != 0x6af;
}
// Ends the statement with the value in a tuple for exceptions; the code before it moves into a block of its own.
static __forceinline void AppendValueForCaller(tagTUPSTACK **stack, tagNODE *node, Tuple *value)
{
    Tuple *use = Tuple::MakeExcept(0x58e, node->type);
    Tuple::AppendSrc(use, value);
    AppendListCall(*stack, use);
    Tuple *region = Tuple::MakeExcept(0x58d, g_103ea4bc);
    Tuple *block = Tuple::MakeBlock();
    Op(region)->list = block;
    Tuple::InsertListAfter(block, (*stack)->head->next, 0);
    (*stack)->head->next = region;
    region->prev = (*stack)->head;
    (*stack)->tail = region;
}
// The tuple after this one, read again at each use as in the original.
static __forceinline Tuple *NextOf(Tuple *t) { Tuple *&next = t->next; __assume(&next != 0); return next; }
// The label all conditional branches of `x && y` or `x || y` go to when its value is made in a temporary: the code of
// the prelist sets the temporary to 0 between two labels.
static __forceinline bool IsShortCircuitValue(tagTUPSTACK *s, Tuple *value, Tuple *&first)
{
    if (!value || !IsKind(value->kind, SYMBOL_LEAVES) || SymOf(value)->kind != 3 || SymOf(value)->definition)
        return false;
    unsigned char kind = s->tail->kind;
    if (kind != KIND_BLOCK || !s->prelist)
        return false;
    Tuple *end = s->prelist->tail;
    if (end->kind != KIND_LABEL)
        return false;
    Tuple *clear = end->prev;
    if (clear->opcode != 0x510 || Tuple::CmpLeafs(Op(clear)->dst, value))
        return false;
    if (Op(clear)->src->kind != KIND_INTCONST || ValueOf(Op(clear)->src) != 0)
        return false;
    Tuple *label = clear->prev;
    if (label->kind != KIND_LABEL)
        return false;
    first = s->prelist->head;
    for (Tuple *t = first->next; t; t = t->next)
        if (IsConditional(t) && ((CodeAddrTuple *)Op(t)->src)->symbol->label != label)
            return false;
    return true;
}
static __forceinline bool HasExcept(tagTUPSTACK *s)
{
    for (Tuple *t = s->head->next; t; t = t->next)
        if (t->kind == KIND_EXCEPT)
            return true;
    return false;
}

// @ 0x10129be0 open 82% other: every operation and every inner switch compared with the original; with a measured profile forced (c2force counts, frame align on) about 97% of the instructions are there; left are the hot or cold place of some 30 blocks, registers and stack slots
Tuple *RdrGetTuples(tagILMAP *il, tagFUNC *func, tagTUPSTACK **pstack, Tuple *cur, int nest, int emitPragma)
{
    tagTUPSTACK *stack = *pstack;
    // One variable each for two places: the original has one stack slot for both.
    tagTUPSTACK *popped;                                // the stack inside a switch, and the lists at the end
    Tuple *tuple;                                       // the tuple at hand; many cases share this one variable
    int done = 0;
    int calleeKind = RDR_NORMAL;                        // what the nodes before a call say about it
    tagSYMBOL *callee = 0;
    int throughPointer = 0;
    int constructorOffset = 0;
    tagRICHTYPE *devirtualizedType = 0;
    long devirtualizedOffset = -1;
    tagSYMBOL *devirtualizedSymbol = 0;
    casenode_st *lastCase;

    for (;;) {
        tagNODE *node = State()->reader->Next();
        State()->node = node;
        if (((State()->field_dce0 && node->op == P1_ARGUMENT) || (Expdat_nodeattrib[node->op] & NEEDS_POSTLIST))
            && stack && stack->postlist && node->op != P1_CALL_BD && node->op != P1_CALL)
            RdrEmitPostList(&stack, node);

        switch (node->op) {
        case P1_NOP:
        case P1_NOP_2A:
        case P1_NOP_2B:
        case P1_NOP_43:
            break;
        case P1_ADD:
        case P1_SUB:
        case P1_MUL:
        case P1_SHL:
        case P1_SHR:
        case P1_MOD:
        case P1_XOR:
        case P1_AND:
        case P1_OR:
        case P1_DIV:
            switch (node->op) {
            case P1_ADD: RdrBinaryOp(&stack, 0x52c, 0); break;
            case P1_SUB: RdrBinaryOp(&stack, 0x52d, 0); break;
            case P1_MUL: RdrBinaryOp(&stack, 0x52e, 0); break;
            case P1_SHL: RdrBinaryOp(&stack, 0x534, 0); break;
            case P1_SHR: RdrBinaryOp(&stack, 0x535, 0); break;
            case P1_MOD: RdrBinaryOp(&stack, 0x530, 0); break;
            case P1_XOR: RdrBinaryOp(&stack, 0x537, 0); break;
            case P1_AND: RdrBinaryOp(&stack, 0x531, 0); break;
            case P1_OR: RdrBinaryOp(&stack, 0x532, 0); break;
            case P1_DIV: RdrBinaryOp(&stack, 0x533, 0); break;
            default: __assume(0);
            }
            break;
        case P1_NEG:
            RdrUnaryOp(&stack, 0x516);
            break;
        case P1_COMPLEMENT:
            RdrUnaryOp(&stack, 0x515);
            break;
        case 0x0f: case 0x10: case 0x11: case 0x12: case 0x13:          // the assignments with an operator
        case 0x15: case 0x16: case 0x17: case 0x18: case 0x19:
            RdrOpEqs(&stack, node);
            break;
        case P1_NOT:
            if (stack->flags & ENTRY_CONDITION) {
                stack->flags ^= ENTRY_AND;
            } else {
                unsigned char condition = RdrGetCondCode(&stack);
                Op(stack->tail)->dst->resultCondition = TupCCInverse[condition];
                Tuple *value = Op(stack->tail)->dst;
                unsigned inverted = ~value->inverted & 1;
                value->inverted = inverted;
            }
            break;
        case P1_ANDAND:
        case P1_OROR: {
            // the left operand's label also serves here if that operand has the same operator
            Tuple *label;
            if ((stack->flags & ENTRY_CONDITION)
                && (((stack->flags & ENTRY_AND) && node->op == P1_ANDAND) || (!(stack->flags & ENTRY_AND) && node->op == P1_OROR)))
                label = stack->list;
            else
                label = 0;
            SwapTop(&stack);
            RdrShortCircuit(&stack, label, node);
            Tuple *list = stack->list;
            SwapTop(&stack);
            RdrShortCircuit(&stack, list, node);
            if (list != stack->list)
                Tuple::InsertListAfter(list, stack->list, 0);
            stack->list = 0;
            Tuple *left, *right;
            RdrTopStackMerge(&stack, &left, &right, 1);
            stack->list = list;
            break;
        }
        case P1_EQ:
        case P1_NE:
        case P1_LT:
        case P1_LE:
        case P1_GT:
        case P1_GE:
            RdrCompareOps(&stack, (p1opcodes_e)node->op);
            break;
        case P1_NAME:
        case P1_NAME_BA:
            RdrOpName(&stack, node, func);
            break;
        case P1_NAME_VALUE:
            RdrOpName(&stack, node, func);
            RdrExtract(stack, node->type, node->size, node->flags, node->align);
            if (node->type.IsBlock())
                State()->blockSize = node->size;
            if (Module()->hasRichTypes) {
                Tuple *t = stack->tail;
                if (t->kind == KIND_SYM && (SymOf(t)->field_9 & 1)) {
                    Push(&stack, MakeIntConstCall(g_103ea4bc, State()->constructorOffset));
                    RdrBinaryOp(&stack, 0x52d, 0);
                }
            }
            SetRichTypeInline(stack, node);
            break;
        case P1_FIELD:
            RdrOpField(&stack, node);
            SetRichType(stack, node);
            break;
        case P1_INDEX:
            RdrOpIndex(&stack, node);
            break;
        case P1_LABEL: {
            Tuple *label = node->sym->label;
            if (!label)
                label = Tuple::MakeLabel(node->sym);
            if (State()->exceptParent) {
                label->flags |= 2;
                if (!State()->exceptTail) {
                    State()->exceptTail = label;
                    Op(State()->exceptParent)->list = State()->exceptTail;
                } else {
                    State()->exceptTail->next = label;
                    label->prev = State()->exceptTail;
                    State()->exceptTail = label;
                }
            } else {
                Push(&stack, label);
            }
            break;
        }
        case P1_DEREF:
        case P1_CONVERT: {
            Tuple *t = stack->tail;
            if (t->kind != KIND_BRANCH) {
                unsigned base = node->type.BaseType();
                if ((1 << base & 0x1e) && base != 3 && base != 4)
                    RdrCheckLongAddrAux(t, 0);
            }
            Dereference(stack, node->type, node->flags);
            SetRichType(stack, node);
            if (WpaBUPass)
                RecordUnsafeCast(func, node);
            break;
        }
        case P1_EXTRACT:
        case P1_TRUNCATE:
            RdrExtract(stack, node->type, node->size, node->flags, node->align);
            if (node->op == P1_TRUNCATE)
                Result(stack->tail)->operandFlags |= 0x200;
            if (node->type.IsBlock())
                State()->blockSize = node->size;
            SetRichType(stack, node);
            if (WpaBUPass && node->op == P1_EXTRACT)
                RecordUnsafeCast(func, node);
            break;
        case P1_ASSIGN:
            RdrAssign(&stack, node);
            if (throughPointer) {
                Tuple *t = stack->tail;
                if (t->opcode == 0x510 && Op(t)->dst->kind == KIND_SYM)
                    SymOf(Op(t)->dst)->field_b |= 1;
            }
            break;
        case P1_CONST: {
            Tuple *t;
            if (node->type.BaseType() == TY_FLOAT) {
                t = Tuple::MakeFloatConst(node->type, (s_realt *)&node->ival);
            } else {
                t = MakeIntConst(node->type, node->ival);
                if (node->flags & 0x1000)
                    Tuple::MarkAsManagedPtrType(t);
            }
            Push(&stack, t);
            break;
        }
        case P1_POSTINC:
        case P1_POSTDEC: {
            unsigned long opcode = node->op == P1_POSTINC ? 0x52c : 0x52d;
            Tuple *amount = RdrTupStackPop(&stack);
            RdrTupStackPush(&stack->postlist, RdrRegenTupVal(stack));
            if (stack->flags & ENTRY_BITFIELD) {
                stack->postlist->flags = stack->flags;
                if (stack->list)
                    stack->postlist->list = Tuple::CopyList(stack->list);
            }
            RdrTupStackPush(&stack->postlist, amount);
            RdrOpEq(&stack->postlist, opcode, node);
            RdrExtract(stack, node->type, node->size, node->flags, node->align);
            stack->flags |= ENTRY_UNUSED;
            break;
        }
        case P1_BITFIELD: {
            tuple = RdrTupStackPop(&stack);
            Tuple *start = RdrTupStackPop(&stack);
            stack->list = tuple;
            Tuple::InsertListAfter(tuple, start, 0);
            if ((unsigned short)node->size)
                stack->flags |= ENTRY_100;
            stack->flags |= ENTRY_BITFIELD;
            break;
        }
        case P1_BRTRUE:
        case P1_BRFALSE: {
            tuple = node->sym->label;
            if (!tuple)
                tuple = Tuple::MakeNewLabel(SymbolOf(node));
            unsigned char condition = RdrGetCondCode(&stack);
            if (node->op == P1_BRFALSE)
                condition = TupCCInverse[condition];
            Tuple *value = RdrTopStackDst(stack, 1, g_103ea4cc);
            value->resultCondition = 0;
            Tuple *branch = Tuple::MakeBranch(0x546, condition, tuple, value, SymOf(value)->definition,
                                              Tuple::InsertListAfter, stack->tail);
            bool inverted = value->inverted;
            branch->branchInverted = inverted;
            value->inverted = 0;
            if (node->op == P1_BRFALSE)
                branch->branchInverted = !branch->branchInverted;
            stack->tail = branch;
            break;
        }
        case P1_GOTO: {
            tuple = node->sym->label;
            if (!tuple)
                tuple = MakeLabel(SymbolOf(node));
            Push(&stack, MakeJump(tuple));
            break;
        }
        case P1_SWITCH: {
            tuple = RdrTopStackDst(stack, 0, g_103ea4cc);
            TupleType type = tuple->type;
            Tuple *copy = Tuple::MakeTmpVar(type);
            stack->tail = Tuple::MakeUnary(0x510, type, copy, tuple, Tuple::InsertListAfter, stack->tail);
            // the statements of the switch, with a stack and a list of their own
            unsigned short line = State()->line;
            Tuple *block = Tuple::MakeBlock();
            popped = 0;
            Tuple *end = RdrGetTuples(il, func, &popped, block, nest, 0);
            Tuple *code = block->next;
            Tuple::Free(block);
            code->prev = 0;
            unsigned short endLine = State()->line;
            State()->line = line;
            if (State()->profiling)
                stack->tail = PogoSwMakeSwitch(State()->cases, code, stack->tail);
            else
                stack->tail = SwGenSwitch(State()->cases, stack->tail);
            Tuple::InsertListAfter(stack->tail, code, 0);
            stack->tail = end;
            State()->line = endLine;
            lastCase = 0;
            State()->cases = 0;
            break;
        }
        case P1_SWITCH_DEFAULT:
            Tuple::Free(RdrTupStackPop(&stack));
            lastCase = (casenode_st *)getmem(MP_READER, sizeof(casenode_st));
            State()->cases = lastCase;
            State()->cases->label = node->sym->label;
            break;
        case P1_SWITCH_CASE: {
            Tuple *value = RdrTupStackPop(&stack);
            lastCase->next = (casenode_st *)getmem(MP_READER, sizeof(casenode_st));
            lastCase = lastCase->next;
            __int64 number = ValueOf(value);
            lastCase->high = number;
            lastCase->low = number;
            lastCase->label = node->sym->label;
            Tuple::Free(value);
            break;
        }
        case P1_INTRINSIC:
            switch ((int)ValueOf(stack->tail)) {
            case 0xd8:
                func->flags_e4 |= 0x1000;
                if ((State()->module->flags_396 & 1) && !func->field_68 && !(func->symbol->attributes & 0x10000000))
                    GSMakeArrayPad(func);
                break;
            case 0xdb:
            case 0x11e:
            case 0x14c:
                func->flags_e4 |= 0x800;
                break;
            case 0x5fd:
                func->flags_e8 |= 0x1000000;
                _ReadWriteBarrier();
                func->flags_e8 |= 0x800000;
                break;
            case 0x5fe: case 0x5ff: case 0x600: case 0x601: case 0x602:
            case 0x604: case 0x605: case 0x606: case 0x607:
                func->flags_e8 |= 0x800000;
                break;
            case 0x65b:
            case 0x65c:
                func->flags_e8 |= 0x2000000;
                break;
            case 0x6c2:
            case 0x6c3:
                func->flags_e8 |= 0x100;
                break;
            }
            // the call itself
        case P1_CALL:
        case P1_CALL_BD:
            RdrFunction(il, &stack, node, nest, func, calleeKind, callee, constructorOffset, devirtualizedType,
                        devirtualizedOffset, devirtualizedSymbol);
            callee = 0;
            SetRichType(stack, node);
            if (calleeKind == RDR_VIRTUAL) {
                devirtualizedType = 0;
                devirtualizedOffset = -1;
                devirtualizedSymbol = 0;
            }
            calleeKind = RDR_NORMAL;
            break;
        case P1_RETURN:
            RdrReturn(func, &stack, node);
            break;
        case P1_QUESTION:
            RdrQuestionOp(&stack, cur, node, 0);
            break;
        case P1_EFFECT: {
            // the entry below the top (below two for a call that returns through memory) moves to the prelist of the top
            tagTUPSTACK *top = stack;
            tagTUPSTACK *below = top->next;
            if (calleeKind > RDR_NORMAL) {
                stack = below->next;
                top->next->next = stack->next;
            } else {
                stack = below;
                top->next = stack->next;
            }
            stack->next = top;
            RdrEndOfExpr(stack);
            if (stack->prelist)
                RdrInsertPrelist(stack);
            Tuple *block = Tuple::MakeBlock();
            Tuple *end = RdrTupStackGen(stack, block);
            if (block->next)
                LinkListAfter(stack->head, block->next);
            else
                end = stack->head;
            stack->tail = end;
            Tuple::Free(block);
            if (stack->postlist)
                RdrAppendPostList(stack);
            tagTUPSTACK *s = stack;
            Tuple *list = s->head->next;
            if (list)
                list->prev = 0;
            stack = s->next;
            RdrFreeTupStack(s);
            if (list)
                PushNew(&stack->prelist, list);
            break;
        }
        case P1_ENTRY:
            RdrEntry(il, func, &stack, node, (RDRFUNCTYPE)calleeKind);
            calleeKind = RDR_NORMAL;
            State()->constructorOffset = constructorOffset;
            constructorOffset = 0;
            break;
        case P1_EXIT:
            PushNew(&stack, MakeExit(func));
            if (State()->endLabelUsed) {
                Tuple::InsertBefore(stack->tail, State()->endLabel);
            } else {
                Tuple::Free(State()->endLabel);
                State()->endLabel = 0;
            }
            break;
        case P1_END_OF_EXPR:
            RdrEndOfExpr(stack);
            break;
        case P1_END_OF_LIST:
            done = 1;
            break;
        case P1_PRAGMA:
            RdrPragma(func, &stack, node, &cur);
            break;
        case P1_SCOPE_BEGIN:
            nest++;
            if (nest > 1) {
                State()->scope = State()->scope->child;
                PragmaTuple *t = MakePragma(0x598);
                t->scope = State()->scope->id;
                Push(&stack, t);
            }
            break;
        case P1_SCOPE_END:
            if (nest > 1) {
                PragmaTuple *t = MakePragma(0x599);
                t->line = CurrentLine();
                t->scope = State()->scope->id;
                Push(&stack, t);
                // the scope is done: the next one takes its place
                State()->scope = State()->scope->parent;
                State()->scope->child = State()->scope->child->child;
                if (State()->scope->child)
                    State()->scope->child->parent = State()->scope;
            }
            if (!node->ival)
                done = 1;
            nest--;
            break;
        case P1_ARGUMENT:
            RdrArgument(stack, node);
            if (Module()->hasRichTypes) {
                Tuple *leaf = Op(stack->tail)->dst;
                leaf->richType = FindRichTypeInline(node->typeId);
            }
            break;
        case P1_FILE: {
            tagSYMBOL *file = node->sym;
            State()->fileName = file->name;
            State()->field_11550 = file->field_c;
            if (wcslen((const wchar_t *)State()->fileName) >= 0x104)
                assert(VLINES_C, 0x74);
            State()->field_dcb0 = 0;
            State()->line = 0;
            break;
        }
        case P1_ADDRESS: {
            Tuple *value = RdrTopStackDst(stack, 0, g_103ea4cc);
            if (stack->head->next) {
                if (Tuple::HasVolatile(value)) {
                    Tuple *made = Tuple::MakeTmpUnary(0x511, value->type, value, Tuple::InsertListAfter, stack->tail);
                    stack->tail = made;
                    value = Op(made)->dst;
                }
                stack->tail = Tuple::MakeTmpUnary(0x517, value->type, value, Tuple::InsertListAfter, stack->tail);
            } else {
                Tuple::InsertListAfter(stack->tail, value, 0);
                stack->tail = value;
            }
            break;
        }
        case P1_PUSH_STATE:
            RdrOpPushState(&stack, node);
            break;
        case P1_STATE_5D:
        case P1_STATE_5E: {
            Tuple *t = Tuple::MakeExcept(node->op == P1_STATE_5D ? 0x57a : 0x57b, g_103ea4bc);
            Op(t)->state = (ExceptState *)getmem(MP_HEAP, sizeof(ExceptState));
            Op(t)->state->field_0 = node->value;
            Op(t)->state->field_8 = node->field_2c;
            RdrTupStackPush(&stack, t);
            break;
        }
        case P1_STATE_60:
        case P1_STATE_62: {
            Tuple *t = Tuple::MakeExcept(node->op == P1_STATE_60 ? 0x57d : 0x57f, g_103ea4bc);
            Op(t)->state = (ExceptState *)getmem(MP_HEAP, sizeof(ExceptState));
            RdrTupStackPush(&stack, t);
            break;
        }
        case P1_STATE_61: {
            Tuple *t = Tuple::MakeExcept(0x57e, g_103ea4bc);
            Op(t)->state = (ExceptState *)getmem(MP_HEAP, sizeof(ExceptState));
            Op(t)->state->field_0 = node->value;
            if (node->symbol18)
                node->symbol18->field_42 |= 0x80;
            Op(t)->state->symbol = node->sym;
            Op(t)->state->field_8 = node->field_2c;
            RdrTupStackPush(&stack, t);
            break;
        }
        case P1_ZERO:
            PushNew(&stack, Tuple::MakeIntConst(g_103ea4bc, 0));
            break;
        case P1_INTCONST:
            RdrTupStackPush(&stack, Tuple::MakeIntConst(g_103ea4bc, node->ival));
            break;
        case P1_ADD_POINTER: {
            RdrBinaryOp(&stack, 0x52c, 1);
            tuple = Op(stack->tail)->dst;
            TupleType pointer = g_103ea4b0;
            SymOf(tuple)->field_38 |= 1;
            if (tuple->type.Size() != pointer.Size()) {
                RdrAddCvts(&tuple, g_103ea4b0, &stack->tail);
            } else {
                SetType(SymOf(tuple)->definition, g_103ea4b0);
                Tuple::ChangeLeafType(tuple, g_103ea4b0);
            }
            break;
        }
        case P1_ADD_IF_NOT_NULL: {
            tuple = RdrTupStackPop(&stack);
            if ((int)ValueOf(tuple)) {
                // x ? x + offset : 0
                RdrTupStackPush(&stack, RdrRegenTupVal(stack));
                SwapTop(&stack);
                RdrTupStackPush(&stack, Tuple::MakeIntConst(stack->tail->type, 0));
                RdrBinaryOp(&stack, 0x53d, 0);
                Op(stack->tail)->dst->resultCondition = 1;
                tagTUPSTACK *postlist = stack->postlist;
                stack->postlist = 0;
                SwapTop(&stack);
                RdrTupStackPush(&stack, tuple);
                RdrBinaryOp(&stack, 0x52c, 0);
                RdrTupStackPush(&stack, Tuple::MakeIntConst(g_103ea4bc, 0));
                RdrQuestionOp(&stack, 0, 0, 0);
                stack->postlist = postlist;
            } else {
                Tuple::Free(tuple);
            }
            break;
        }
        case P1_SUB_BASE: {
            RdrBinaryOp(&stack, 0x52d, 1);
            if (stack->tail->opcode == 0x52d) {
                tuple = stack->tail;
                unsigned char kind = Op(tuple)->src->kind;
                if (kind == KIND_INTCONST)
                    RdrRemoveBaseComp(tuple);
            }
            break;
        }
        case P1_EXCEPT_8D: {
            RdrPreHoistTuples(stack, Tuple::MakeExcept(0x573, g_103ea4bc));
            tuple = RdrTopStackDst(stack, 0, g_103ea4cc);
            RdrAddCvts(&tuple, g_103ea4bc, &stack->tail);
            Tuple *t = Tuple::MakeExcept(0x574, g_103ea4bc);
            Tuple::AppendSrc(t, tuple);
            AppendListCall(stack, t);
            break;
        }
        case P1_EXCEPT_8E: {
            Tuple *t;
            if (func->flags_e8 & 2) {
                t = Tuple::MakeExcept(0x586, g_103ea4bc);
                Op(t)->state = (ExceptState *)getmem(MP_HEAP, sizeof(ExceptState));
            } else {
                t = Tuple::MakeExcept(0x56f, g_103ea4bc);
            }
            RdrTupStackPush(&stack, t);
            break;
        }
        case P1_EXCEPT_8F:
            RdrTupStackPush(&stack, Tuple::MakeExcept(0x56d, g_103ea4bc));
            break;
        case P1_EXCEPT_90:
            RdrTupStackPush(&stack, Tuple::MakeExcept(0x56e, g_103ea4bc));
            break;
        case P1_CONSTRUCTOR:
            calleeKind = RDR_CONSTRUCTOR;
            if (State()->module->hasRichTypes)
                constructorOffset = node->value;
            break;
        case P1_VIRTUAL:
            calleeKind = RDR_VIRTUAL;
            if (TypeSystem::builder) {
                if (TypeSystem::builder.value->ShouldBuildTypes(State()->module)) {
                    tagCALLGRAPHNODE *caller = func->symbol->node;
                    if (caller && WpaBUPass && !(caller->field_b3 & 2))
                        RdrFindDevirtualizationParams(node, devirtualizedType, devirtualizedOffset, devirtualizedSymbol);
                }
            } else if (State()->module->hasRichTypes) {
                devirtualizedSymbol = node->tree->left->node->sym;
            }
            break;
        case P1_TEMPORARY: {
            int type = iltype(node->type);
            if ((node->flags & 0x1000) && (State()->module->flags_398 & 2))
                type = 0xc;
            int size = node->type.IsBlock() ? node->size : node->type.Size();
            tagSYMBOL *sym = do_allotemp(func, node->field_2c, type, size, node->align, node->flags & 0x2000);
            if (InDPStubProcessing())
                sym->typeId = node->typeId;
            sym->richType = FindRichTypeCold(node->typeId);
            PushNew(&stack, Tuple::MakeUserAddr(sym));
            break;
        }
        case P1_THUNK:
            RdrOpThunkX(il, &stack, nest, func);
            break;
        case P1_NO_RETURN_VALUE: {
            int discard = 0;
            if (stack->postlist)
                discard = 1;
            if (HasExcept(stack))
                discard = 1;
            if (discard == 1) {
                RdrFreePreList(stack);
                RdrFreePostList(stack);
                if (stack->list) {
                    Tuple::FreeList(stack->list);
                    stack->list = 0;
                }
                stack->flags = 0;
                Tuple::FreeList(stack->head->next);
                stack->head->next = 0;
                stack->tail = stack->head;
                break;
            }
            tuple = RdrTopStackDst(stack, 0, g_103ea4cc);
            Tuple *first;                               // the block at the start of the prelist
            if (IsShortCircuitValue(stack, tuple, first)) {
                // each conditional branch gets the value of its condition instead
                Tuple *t = NextOf(first);
                RdrTupStackPush(&stack, Tuple::MakeBlock());
                for (Tuple *next; t; t = next) {
                    next = t->next;
                    if (!IsConditional(t))
                        continue;
                    Tuple::Unlink(t);
                    RdrTupStackPush(&stack, t);
                    SduMoveTreeBefore(t, Op(t)->setters->setter);
                    unsigned char condition = t->branchCondition;
                    Tuple::InsertBefore(t, Tuple::Copy(Op(t->prev)->dst, MP_HEAP));
                    t->prev->resultCondition = condition;
                    stack->tail = t->prev;
                    Tuple::Unlink(t);
                    Tuple::Free(t);
                    RdrTupStackPush(&stack, Tuple::MakeIntConst(g_103ea4bc, 1));
                    RdrTupStackPush(&stack, Tuple::MakeIntConst(g_103ea4bc, 0));
                    RdrQuestionOp(&stack, 0, 0, 1);
                    tuple = RdrTopStackDst(stack, 0, g_103ea4cc);
                    AppendValueForCaller(&stack, node, tuple);
                    Tuple *right;
                    RdrTopStackMerge(&stack, &tuple, &right, 1);
                }
                SwapTop(&stack);
                RdrFreePreList(stack);
                RdrFreePostList(stack);
                Tuple::FreeList(stack->head->next);
                stack->tail = stack->head;
                RdrTupStackPop(&stack);
                tuple = 0;
            }
            RdrFreePreList(stack);
            RdrFreePostList(stack);
            if (tuple) {
                AppendValueForCaller(&stack, node, tuple);
                if (tuple->kind == KIND_INTCONST && ValueOf(tuple) == 0) {
                    stack->tail = Tuple::MakeBranch(0x54e, 0, State()->endLabel, 0, 0, Tuple::InsertListAfter, stack->tail);
                    State()->endLabelUsed = true;
                }
            }
            for (tagILTREE *tree = node->tree->parent; tree; tree = tree->parent) {
                if (tree->op == P1_QUESTION) {
                    AppendListCall(stack, Tuple::MakeIntConst(g_103ea4bc, 0));
                    break;
                }
            }
            break;
        }
        case P1_TEXT:
            RdrTupStackPush(&stack, Tuple::MakeTextConst(node->text));
            break;
        case P1_CALLEE:
            callee = node->sym;
            calleeKind = RDR_THUNK;
            break;
        case P1_OVERFLOW:
            if (State()->managed) {
                RdrOverflowcheck(&stack);
            } else {
                Tuple::Free(RdrTupStackPop(&stack));
                if (!(stack->flags & ENTRY_CHECKED)) {
                    Tuple *made = SymOf(RdrTopStackDst(stack, 0, g_103ea4cc))->definition;
                    Tuple *left = Tuple::MakeTmpUnary(0x50d, made->type, Op(made)->src, Tuple::InsertListAfter, stack->tail);
                    Tuple *right = Tuple::MakeTmpUnary(0x50d, made->type, Op(made)->src->next, Tuple::InsertListAfter, left);
                    Tuple *opcode = Tuple::MakeTmpUnary(0x50d, made->type, Tuple::MakeIntConst(g_103ea4bc, made->opcode),
                                                        Tuple::InsertListAfter, right);
                    stack->tail = Tuple::MakeTmpIntrinsic(0x50d, made->type, Op(left)->dst, Op(right)->dst, Op(opcode)->dst, 0,
                                                          0xbb6, Tuple::InsertListAfter, opcode);
                    Tuple::Remove(made, 0);
                }
            }
            break;
        default:
            assert(READER_C, 0xed1);
        }

        throughPointer = node->op == P1_DEREF && node->type.IsPointer();
        if (node->op == P1_END_OF_EXPR || (Expdat_nodeattrib[node->op] & ENDS_STATEMENT)) {
            if (done)
                break;
            if (!stack)
                continue;
            // the statement is complete: its tuples go behind `cur`
            if (State()->statementScope && emitPragma) {
                PragmaTuple *t = (PragmaTuple *)Tuple::MakePragma(0x598);
                t->scope = State()->statementScope;
                t->field_24 = 1;
                Tuple::InsertListAfter(cur, t, 0);
                cur = t;
            }
            popped = stack->prelist;
            while (popped) {
                cur = RdrTupStackGen(popped, cur);
                RdrTupStackPop(&popped);
            }
            stack->prelist = 0;
            cur = Generate(stack, cur);
            popped = stack->postlist;
            while (popped) {
                cur = RdrTupStackGen(popped, cur);
                RdrTupStackPop(&popped);
            }
            stack->postlist = 0;
            Drop(&stack);
            if (State()->statementScope && emitPragma) {
                PragmaTuple *t = (PragmaTuple *)Tuple::MakePragma(0x599);
                t->scope = State()->statementScope;
                t->field_24 = 1;
                Tuple::InsertListAfter(cur, t, 0);
                cur = t;
                tls_0.state.statementScope = 0;
            }
        } else if (done) {
            break;
        }
    }
    *pstack = stack;
    return cur;
}
