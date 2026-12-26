// build: ltcg
// Counts for the blocks of a region that never ran itself, worked out from how often it is entered and the
// probabilities of its branches.
#include "flow_counts.h"

__declspec(thread) ThreadBlock tls_0;
typedef unsigned __int64 BitWord;
extern BitWord BIT_masks[64];
struct tagBV {
    BitWord *words;
};
struct tagGRAPHEDGE {
    tagGRAPHEDGE *nextOut;
    tagGRAPHEDGE *nextIn;                               // 0x4
    tagGRAPHNODE *source;                               // 0x8
    tagGRAPHNODE *sink;                                 // 0xc
};
struct tagGRAPHNODE {
    char field_0[0xc];
    tagGRAPHEDGE *outgoing;                             // 0xc
};
CHECKED_READ(probability)

// These are marked in other files; the linker needs to see here which registers they leave alone.
__declspec(noinline) void FgTakenNotTaken(tagBLOCK *block, tagARC **taken, tagARC **notTaken)
{
    tagARC *first = block->succs;
    tagARC *second = first->nextSucc;
    *taken = first;
    tagBLOCK *to = second->to;
    *notTaken = second;
    if (to != block->next) {
        *taken = second;
        *notTaken = first;
    }
}
__declspec(noinline) tagGRAPHEDGE *GrFindEdge(tagGRAPHNODE *source, tagGRAPHNODE *sink)
{
    for (tagGRAPHEDGE *edge = source->outgoing; edge; edge = edge->nextOut)
        if (edge->sink == sink)
            return edge;
    return 0;
}
__declspec(noinline) unsigned char FbvTestBit(tagBV *bv, unsigned long bit)
{
    if (!(bv->words[bit >> 6] & BIT_masks[bit & 63]))
        return 0;
    return 1;
}
__declspec(noinline) __int64 PogoFgBackArcCount(tagARC *arc)
{
    tagBLOCK *block = arc->from;
    Tuple *last = block->last->prev;
    if (IsConditional(last)) {
        tagPROBEINFO *probe = last->probe;
        if (last->label->symbol->label->block == arc->to)
            return probe->taken;
        return probe->notTaken;
    }
    __int64 count = 0;
    for (tagARC *in = block->preds; in; in = in->nextPred) {
        if (in->from->last->prev->kind == KIND_SWITCH)
            count += in->count;
        else
            count += PogoFgBackArcCount(in);
    }
    return count;
}

// `share` is in units of 1/100000000; the result is rounded.
static __forceinline __int64 Share(__int64 share, __int64 count)
{
    return (share * count / 10000000 + 5) / 10;
}
static __forceinline bool IsTwoWay(Tuple *t) { return IsConditional(t) && t->opcode != OP_JUMP_IF; }

// How often `block` is entered: the counts of the arcs that lead to it, and of a loop the turns its pragma gives.
static __forceinline void CountIntoBlock(tagBLOCK *block, __int64 &count)
{
    count = 0;
    int back = 0;
    for (tagARC *arc = block->preds; arc; arc = arc->nextPred) {
        if (arc->counted) {
            count += arc->count;
        } else if (arc->from->flags & 1) {
            back++;
            arc->count = PogoFgBackArcCount(arc);
        }
    }
    if (back) {
        Tuple *head = block->first->next;
        __int64 *trips = (__int64 *)head->field_38;
        __int64 more;
        if (*trips <= 100000000) {
            more = 0;
        } else {
            more = Share(*trips, count) - count;
            if (more < 0)
                State()->inconsistent = 1;
        }
        count += more;
        head->field_38 = 0;
    }
}

// Without `last` everything from `first` on is counted, and `entered` is the count of `first`; otherwise `entered` is what
// leaves the region through its last block or its loops, and goes down with every exit that has got its share.
// `limit` has no value without `last`; the original compares with it all the same.
// @ 0x1020c430 forced speed off; counts entry=0 fill; frame align pad-callee
void PogoFgGenCountsRegion(tagBLOCK *first, tagBLOCK *last, __int64 entered)
{
    tagARC *taken, *notTaken;                           // shared by the three places that ask for them, as the frame shows
    int exits;
    int limit;
    __int64 count;
    tagBLOCK *block = first;
    bool known;                                         // `count` is that of `first` already
    if (!last) {
        count = entered;
        known = true;
        exits = -1;
    } else {
        limit = first->number;
        tagBLOCK *boundary = 0;
        for (tagBLOCK *inner = first; inner != last; inner = inner->next) {
            for (tagARC *arc = inner->preds; arc; arc = arc->nextPred) {
                if (!arc->counted) {
                    tagBLOCK *from = arc->from;
                    int number = inner->number;
                    int source = from->number;
                    if (inner->number <= source && FbvTestBit((tagBV *)from->dominators, number) && source > limit) {
                        boundary = arc->from;
                        limit = boundary->number;
                    }
                }
            }
        }
        if (!boundary) {
            boundary = last;
            limit = last->number;
        }
        exits = 0;
        for (tagBLOCK *inner = first; inner != boundary; inner = inner->next) {
            if (IsTwoWay(inner->last->prev)) {
                FgTakenNotTaken(inner, &taken, &notTaken);
                if (taken->to->number > limit)
                    exits++;
            }
        }
        Tuple *branch = boundary->last->prev;
        if (IsTwoWay(branch)) {
            tagPROBEINFO *probe = branch->probe;
            if (probe->notTaken)
                exits++;
        }
        if (!exits)
            entered = 0;
        known = false;
    }
    // With a known count the original enters this loop in its middle, behind the count of the arcs. The label `default`
    // stands inside the loop for that alone: the switch does what a jump into the loop would do. (With `case true` there
    // the compiler keeps a test of `known`.)
    switch (known) {
    case false:
        for (; block; block = block->next) {
            CountIntoBlock(block, count);
    default:
            block->count = count;
            block->counted = 1;
            Tuple *t = block->first;
            while ((t = t->next) != block->last) {
                if (t->flags & TUPLE_IS_INSTR) {
                    tagPROBEINFO *probe = t->probe;
                    if (probe && probe->kind == PROBE_INTRINSIC) {
                        __int64 calls = Share(probe->defaultCount, count);
                        probe->notTaken = calls;
                        count -= calls;
                    }
                }
            }
            Tuple *branch = block->last->prev;
            if (Read_opcode(branch) == OP_JUMP_IF) {
                if (block->succs && !block->succs->nextSucc) {
                    notTaken = block->succs;
                } else {
                    FgTakenNotTaken(block, &taken, &notTaken);
                    taken->count = count;
                    taken->counted = 1;
                }
                notTaken->count = 0;
                notTaken->counted = 1;
            } else if (IsConditional(branch)) {
                tagPROBEINFO *probe = branch->probe;
                FgTakenNotTaken(block, &taken, &notTaken);
                if (taken->to->number > limit) {
                    if (--exits == 0) {
                        taken->count = entered;
                        taken->counted = 1;
                    }
                } else if (notTaken->to->number > limit && probe->notTaken) {
                    exits = 0;
                    taken->count = count - entered;
                    taken->counted = 1;
                }
                __int64 part;
                if (taken->counted) {
                    part = taken->count;
                } else {
                    __int64 times = probe->taken;
                    __int64 all = times + probe->notTaken;
                    if (all == 0)
                        part = 0;
                    else
                        part = (__int64)((double)times * 10.0 / (double)all * (double)count / 10.0);
                }
                taken->count = part;
                count -= part;
                probe->taken = part;
                notTaken->count = count;
                probe->notTaken = count;
                notTaken->counted = 1;
                taken->counted = 1;
                if (taken->to->number > limit)
                    entered -= part;
                else if (notTaken->to->number > limit)
                    entered -= count;
            } else if (branch->kind == KIND_SWITCH) {
                tagPROBEINFO *probe = branch->probe;
                Tuple *def = branch->condition;
                int live = 0;
                if (def && probe->defaultProbability)
                    live = 1;
                for (SwitchCase *c = branch->cases; c; c = c->next)
                    if (Read_probability(c->counts))
                        live++;
                __int64 left = count;
                if (def) {
                    tagARC *arc = FindArc(block, def->block);
                    __int64 part = Share(probe->defaultProbability, count);
                    left -= part;
                    if (probe->defaultProbability)
                        live--;
                    arc->count = part;
                    arc->counted = 1;
                }
                for (SwitchCase *c = branch->cases; c; c = c->next) {
                    CaseCounts *counts = c->counts;
                    tagBLOCK *to = c->label->block;
                    tagARC *arc = FindArc(block, to);
                    while (arc->counted || arc->to != to)
                        arc = arc->nextSucc;
                    __int64 part;
                    if (counts->probability) {
                        if (live == 1)
                            part = left;
                        else
                            part = Share(counts->probability, count);
                        left -= part;
                        live--;
                    } else {
                        part = 0;
                    }
                    arc->count = part;
                    arc->counted = 1;
                }
            } else {
                tagARC *arc = block->succs;
                if (arc) {
                    arc->count = count;
                    arc->counted = 1;
                }
            }
            if (block == last)
                break;
        }
    }
}
