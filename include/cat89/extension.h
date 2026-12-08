#ifndef CAT89_EXTENSION_H
#define CAT89_EXTENSION_H

#include <cat89.h>

/* Controlled construction points for independent backends.
 *
 * A backend uses a private, unique token with static storage duration.
 * Tokens identify implementations, not mathematical objects or categories.
 * No global registry is involved. A token must remain valid for the
 * category lifetime and must not be shared by incompatible backends.
 *
 * The ordinary constructor remains available for anonymous backends.
 * On failure, ctx remains caller-owned. The token is borrowed.
 */
cat89_status cat89_extension_category_new(
    const cat89_category_ops *ops, void *ctx, const void *token,
    const cat89_allocator *allocator, cat89_category **out);

/* Borrow the context only when the token matches. A matching backend may
 * have a NULL context. A missing/mismatched token is CAT89_DOMAIN.
 * On failure, *out is NULL. No foreign context is inspected.
 * The category must remain live while the context is used.
 */
cat89_status cat89_extension_category_context(
    const cat89_category *category, const void *token, void **out);

#endif
