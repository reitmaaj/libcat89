#ifndef CAT89_FINSET_REACHABILITY_H
#define CAT89_FINSET_REACHABILITY_H

#include <cat89/finset.h>

/* Indexed least fixed point for the finite relation X <- E -> X.
 * For seed S and enabled edges P, compute
 * R = S union exists_source(P intersect target^* R).
 * Distances are first-discovery ranks, or (size_t)-1 if unreachable.
 * This is a separate capability, not a change to the category core.
 * The immutable span legs are copied; the category is retained.
 * Mutable cache: do not use one instance concurrently. */
typedef struct cat89_finset_reachability cat89_finset_reachability;

cat89_status cat89_finset_reachability_new(
    cat89_category *category, const cat89_mor *source,
    const cat89_mor *target, const cat89_allocator *allocator,
    cat89_finset_reachability **out);

void cat89_finset_reachability_release(cat89_finset_reachability *reach);

/* seed: X -> [2], enabled: E -> [2]. Caller owns output buffer.
 * Exact length = |X|. NULL accepted for empty X.
 * Unchanged inputs reuse the previous solution; additions to enabled
 * edges propagate decreases; deletions or seed changes recompute.
 * All validation precedes mutation of cached semantic state. */
cat89_status cat89_finset_reachability_update(
    cat89_finset_reachability *reach, const cat89_mor *seed,
    const cat89_mor *enabled, size_t *distance, size_t length);

#endif
