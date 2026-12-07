#include "cat89_priv.h"
#include <cat89/finset.h>

struct logic
{
    cat89_category *category;
    const cat89_obj *truth;
    cat89_allocator allocator;
};

static cat89_status new_map(struct logic *l, const cat89_obj *obj,
                             size_t **out, size_t *n)
{
    size_t bytes;
    cat89_status st;

    *out = NULL;
    st = cat89_finset_cardinality(l->category, obj, n);
    if (st != CAT89_OK || *n == 0)
    {
        return st;
    }
    st = cat89_priv_size_mul(*n, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_priv_alloc(&l->allocator, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

static cat89_status finish(struct logic *l, const cat89_obj *obj,
                            size_t *map, size_t n, cat89_status st,
                            cat89_mor **out)
{
    if (st == CAT89_OK)
    {
        st = cat89_finset_mor(l->category, obj, l->truth, map, n, out);
    }
    if (map != NULL)
    {
        cat89_priv_free(&l->allocator, map);
    }
    return st;
}

static cat89_status top(void *ctx, const cat89_obj *obj, cat89_mor **out)
{
    struct logic *l = ctx;
    size_t *map;
    size_t n;
    size_t i;
    cat89_status st;

    st = new_map(l, obj, &map, &n);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < n; ++i)
    {
        map[i] = 1;
    }
    return finish(l, obj, map, n, st, out);
}

static cat89_status negate(void *ctx, cat89_mor *p, cat89_mor **out)
{
    struct logic *l = ctx;
    const cat89_obj *obj;
    size_t *map;
    size_t n;
    size_t i;
    size_t value;
    cat89_status st;

    st = cat89_dom(l->category, p, &obj);
    if (st == CAT89_OK)
    {
        st = new_map(l, obj, &map, &n);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < n && st == CAT89_OK; ++i)
    {
        st = cat89_finset_apply(l->category, p, i, &value);
        if (st == CAT89_OK)
        {
            map[i] = value == 0 ? 1 : 0;
        }
    }
    return finish(l, obj, map, n, st, out);
}

static cat89_status meet(void *ctx, cat89_mor *p, cat89_mor *q,
                         cat89_mor **out)
{
    struct logic *l = ctx;
    const cat89_obj *obj;
    size_t *map;
    size_t n;
    size_t i;
    size_t a;
    size_t b;
    cat89_status st;

    st = cat89_dom(l->category, p, &obj);
    if (st == CAT89_OK)
    {
        st = new_map(l, obj, &map, &n);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < n && st == CAT89_OK; ++i)
    {
        st = cat89_finset_apply(l->category, p, i, &a);
        if (st == CAT89_OK)
        {
            st = cat89_finset_apply(l->category, q, i, &b);
        }
        if (st == CAT89_OK)
        {
            map[i] = a != 0 && b != 0 ? 1 : 0;
        }
    }
    return finish(l, obj, map, n, st, out);
}

static cat89_status image(struct logic *l, cat89_mor *f, cat89_mor *p,
                           size_t *map)
{
    const cat89_obj *domain;
    size_t n;
    size_t i;
    size_t value;
    size_t index;
    cat89_status st;

    st = cat89_dom(l->category, f, &domain);
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(l->category, domain, &n);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < n && st == CAT89_OK; ++i)
    {
        st = cat89_finset_apply(l->category, p, i, &value);
        if (st == CAT89_OK && value != 0)
        {
            st = cat89_finset_apply(l->category, f, i, &index);
            if (st == CAT89_OK)
            {
                map[index] = 1;
            }
        }
    }
    return st;
}

static cat89_status exists(void *ctx, cat89_mor *f, cat89_mor *p,
                           cat89_mor **out)
{
    struct logic *l = ctx;
    const cat89_obj *obj;
    size_t *map;
    size_t n;
    size_t i;
    cat89_status st;

    st = cat89_cod(l->category, f, &obj);
    if (st == CAT89_OK)
    {
        st = new_map(l, obj, &map, &n);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < n; ++i)
    {
        map[i] = 0;
    }
    st = image(l, f, p, map);
    return finish(l, obj, map, n, st, out);
}

static void destroy(void *ctx)
{
    struct logic *l = ctx;

    cat89_priv_free(&l->allocator, l);
}

static const cat89_predicate_ops ops = {top, negate, meet, exists, destroy};

cat89_status cat89_finset_predicate_new(cat89_category *category,
                                       const cat89_allocator *allocator,
                                       cat89_predicate_doctrine **out)
{
    struct logic *l;
    const cat89_obj *truth;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!cat89_priv_finset_is_category(category))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_finset_obj(category, 2, &truth);
    if (st != CAT89_OK)
    {
        return st;
    }
    l = cat89_priv_alloc(allocator, sizeof(*l));
    if (l == NULL)
    {
        return CAT89_NOMEM;
    }
    l->category = category;
    l->truth = truth;
    l->allocator = *allocator;
    st = cat89_predicate_new(category, truth, &ops, l, allocator, out);
    if (st != CAT89_OK)
    {
        destroy(l);
    }
    return st;
}
