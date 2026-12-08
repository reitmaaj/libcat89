#ifndef CAT89_REWRITING_H
#define CAT89_REWRITING_H

#include <cat89.h>

/* Monic double-pushout rewriting in the finite ACSet instance category.
 *
 * rule: L <- K -> R; match: L -> G. Every component of the three
 * morphisms must be injective. For a dangling match, return NOT_FOUND;
 * for nonmonic input, NOT_SUPPORTED.
 *
 * On success the result owns the four arrows in the two pushout squares:
 *
 *       L <- K -> R
 *       |    |    |
 *       G <- D -> H
 *
 * D and H are borrowed category objects. On failure the result is empty.
 * As with all ACSet objects, any constructed intermediate objects survive
 * until category release, even if a subsequent allocation fails.
 */
typedef struct cat89_rewriting_result
{
    const cat89_obj *context;
    const cat89_obj *result;
    cat89_mor *interface_to_context;
    cat89_mor *context_to_host;
    cat89_mor *context_to_result;
    cat89_mor *replacement_to_result;
} cat89_rewriting_result;

cat89_status cat89_rewriting_dpo(cat89_category *category,
    cat89_mor *left, cat89_mor *right, cat89_mor *match,
    const cat89_allocator *allocator, cat89_rewriting_result *out);
void cat89_rewriting_result_clear(cat89_category *category,
                                  cat89_rewriting_result *result);

#endif
