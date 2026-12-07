#include "cat89_priv.h"
#include <cat89/finset.h>

struct ordinal
{
    size_t size;
    struct ordinal *next;
};

struct function
{
    unsigned long refs;
    const struct ordinal *dom;
    const struct ordinal *cod;
    size_t *map;
    struct function *next;
};

struct finset_ctx
{
    cat89_allocator allocator;
    struct ordinal *objects;
    struct function *morphisms;
};

static const struct ordinal *ordinal_of(const cat89_obj *obj)
{
    return (const struct ordinal *)(const void *)obj;
}

static const struct function *function_of(const cat89_mor *mor)
{
    return (const struct function *)(const void *)mor;
}

static int owns_obj(void *ctx, const cat89_obj *obj)
{
    struct finset_ctx *fs = ctx;
    struct ordinal *o;

    for (o = fs->objects; o != NULL; o = o->next)
    {
        if ((const cat89_obj *)(const void *)o == obj)
        {
            return 1;
        }
    }
    return 0;
}

static int owns_mor(void *ctx, const cat89_mor *mor)
{
    struct finset_ctx *fs = ctx;
    struct function *f;

    for (f = fs->morphisms; f != NULL; f = f->next)
    {
        if ((const cat89_mor *)(const void *)f == mor)
        {
            return 1;
        }
    }
    return 0;
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    (void)ctx;
    return ordinal_of(a)->size == ordinal_of(b)->size;
}

static cat89_status dom(void *ctx, const cat89_mor *mor,
                        const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)function_of(mor)->dom;
    return CAT89_OK;
}

static cat89_status cod(void *ctx, const cat89_mor *mor,
                        const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)function_of(mor)->cod;
    return CAT89_OK;
}

static void dispose(struct finset_ctx *fs, struct function *f)
{
    if (f->map != NULL)
    {
        cat89_priv_free(&fs->allocator, f->map);
    }
    cat89_priv_free(&fs->allocator, f);
}

static cat89_status function_new(struct finset_ctx *fs,
                                const struct ordinal *a,
                                const struct ordinal *b,
                                struct function **out)
{
    struct function *f;
    size_t bytes;
    cat89_status st;

    *out = NULL;
    st = cat89_priv_size_mul(a->size, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    f = cat89_priv_alloc(&fs->allocator, sizeof(*f));
    if (f == NULL)
    {
        return CAT89_NOMEM;
    }
    f->map = NULL;
    if (bytes != 0)
    {
        f->map = cat89_priv_alloc(&fs->allocator, bytes);
        if (f->map == NULL)
        {
            dispose(fs, f);
            return CAT89_NOMEM;
        }
    }
    f->refs = 1;
    f->dom = a;
    f->cod = b;
    f->next = NULL;
    *out = f;
    return CAT89_OK;
}

static void publish(struct finset_ctx *fs, struct function *f,
                    cat89_mor **out)
{
    f->next = fs->morphisms;
    fs->morphisms = f;
    *out = (cat89_mor *)(void *)f;
}

static cat89_status identity(void *ctx, const cat89_obj *obj,
                             cat89_mor **out)
{
    struct finset_ctx *fs = ctx;
    struct function *f;
    size_t i;
    cat89_status st;

    st = function_new(fs, ordinal_of(obj), ordinal_of(obj), &f);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < f->dom->size; ++i)
    {
        f->map[i] = i;
    }
    publish(fs, f, out);
    return CAT89_OK;
}

static cat89_status compose(void *ctx, const cat89_mor *g,
                            const cat89_mor *f, cat89_mor **out)
{
    struct finset_ctx *fs = ctx;
    const struct function *left = function_of(f);
    const struct function *right = function_of(g);
    struct function *result;
    size_t i;
    cat89_status st;

    st = function_new(fs, left->dom, right->cod, &result);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < left->dom->size; ++i)
    {
        result->map[i] = right->map[left->map[i]];
    }
    publish(fs, result, out);
    return CAT89_OK;
}

static cat89_status retain(void *ctx, cat89_mor *mor)
{
    struct function *f = (struct function *)(void *)mor;

    (void)ctx;
    return cat89_priv_ref_inc(&f->refs);
}

static void release(void *ctx, cat89_mor *mor)
{
    struct finset_ctx *fs = ctx;
    struct function *f = (struct function *)(void *)mor;
    struct function **link;

    if (!cat89_priv_ref_dec(&f->refs))
    {
        return;
    }
    for (link = &fs->morphisms; *link != NULL; link = &(*link)->next)
    {
        if (*link == f)
        {
            *link = f->next;
            dispose(fs, f);
            return;
        }
    }
}

static void destroy(void *ctx)
{
    struct finset_ctx *fs = ctx;
    struct ordinal *o;
    struct function *f;

    while (fs->morphisms != NULL)
    {
        f = fs->morphisms;
        fs->morphisms = f->next;
        dispose(fs, f);
    }
    while (fs->objects != NULL)
    {
        o = fs->objects;
        fs->objects = o->next;
        cat89_priv_free(&fs->allocator, o);
    }
    cat89_priv_free(&fs->allocator, fs);
}

static const cat89_category_ops ops = {
    dom, cod, identity, compose, same, retain, release, owns_obj, owns_mor,
    destroy};

static cat89_status obj_equal(void *ctx, const cat89_obj *a,
                              const cat89_obj *b, int *out)
{
    *out = same(ctx, a, b);
    return CAT89_OK;
}

static cat89_status mor_equal(void *ctx, const cat89_mor *a,
                              const cat89_mor *b, int *out)
{
    const struct function *f = function_of(a);
    const struct function *g = function_of(b);
    size_t i;

    (void)ctx;
    *out = 0;
    if (f->dom->size != g->dom->size || f->cod->size != g->cod->size)
    {
        return CAT89_OK;
    }
    for (i = 0; i < f->dom->size; ++i)
    {
        if (f->map[i] != g->map[i])
        {
            return CAT89_OK;
        }
    }
    *out = 1;
    return CAT89_OK;
}

static const cat89_eq_ops eq_ops = {obj_equal, mor_equal, NULL};

static struct finset_ctx *context(const cat89_category *category)
{
    return cat89_priv_category_ctx_for(category, dom);
}

cat89_status cat89_finset_category_new(const cat89_allocator *allocator,
                                      cat89_category **out_category,
                                      cat89_eq **out_eq)
{
    struct finset_ctx *fs;
    cat89_category *category;
    cat89_status st;

    if (out_eq != NULL)
    {
        *out_eq = NULL;
    }
    if (out_category == NULL)
    {
        return CAT89_INVALID;
    }
    *out_category = NULL;
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    if (allocator->alloc == NULL || allocator->free == NULL ||
        allocator->realloc == NULL)
    {
        return CAT89_INVALID;
    }
    fs = cat89_priv_alloc(allocator, sizeof(*fs));
    if (fs == NULL)
    {
        return CAT89_NOMEM;
    }
    fs->allocator = *allocator;
    fs->objects = NULL;
    fs->morphisms = NULL;
    st = cat89_category_new(&ops, fs, allocator, &category);
    if (st != CAT89_OK)
    {
        destroy(fs);
        return st;
    }
    if (out_eq != NULL)
    {
        st = cat89_eq_new(category, &eq_ops, NULL, allocator, out_eq);
        if (st != CAT89_OK)
        {
            cat89_category_release(category);
            return st;
        }
    }
    *out_category = category;
    return CAT89_OK;
}

cat89_status cat89_finset_obj(cat89_category *category, size_t cardinality,
                             const cat89_obj **out_obj)
{
    struct finset_ctx *fs = context(category);
    struct ordinal *o;

    if (out_obj == NULL)
    {
        return CAT89_INVALID;
    }
    *out_obj = NULL;
    if (fs == NULL)
    {
        return CAT89_INVALID;
    }
    for (o = fs->objects; o != NULL; o = o->next)
    {
        if (o->size == cardinality)
        {
            *out_obj = (const cat89_obj *)(const void *)o;
            return CAT89_OK;
        }
    }
    o = cat89_priv_alloc(&fs->allocator, sizeof(*o));
    if (o == NULL)
    {
        return CAT89_NOMEM;
    }
    o->size = cardinality;
    o->next = fs->objects;
    fs->objects = o;
    *out_obj = (const cat89_obj *)(const void *)o;
    return CAT89_OK;
}

cat89_status cat89_finset_mor(cat89_category *category, const cat89_obj *a,
                             const cat89_obj *b, const size_t *mapping,
                             size_t length, cat89_mor **out_mor)
{
    struct finset_ctx *fs = context(category);
    struct function *f;
    size_t i;
    cat89_status st;

    if (out_mor == NULL)
    {
        return CAT89_INVALID;
    }
    *out_mor = NULL;
    if (fs == NULL || !cat89_owns_obj(category, a) ||
        !cat89_owns_obj(category, b))
    {
        return CAT89_INVALID;
    }
    if (length != ordinal_of(a)->size || (length != 0 && mapping == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < length; ++i)
    {
        if (mapping[i] >= ordinal_of(b)->size)
        {
            return CAT89_DOMAIN;
        }
    }
    st = function_new(fs, ordinal_of(a), ordinal_of(b), &f);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < length; ++i)
    {
        f->map[i] = mapping[i];
    }
    publish(fs, f, out_mor);
    return CAT89_OK;
}

cat89_status cat89_finset_cardinality(const cat89_category *category,
                                     const cat89_obj *obj, size_t *out_size)
{
    if (out_size == NULL)
    {
        return CAT89_INVALID;
    }
    *out_size = 0;
    if (context(category) == NULL || !cat89_owns_obj(category, obj))
    {
        return CAT89_INVALID;
    }
    *out_size = ordinal_of(obj)->size;
    return CAT89_OK;
}

cat89_status cat89_finset_apply(const cat89_category *category,
                               const cat89_mor *mor, size_t index,
                               size_t *out_index)
{
    const struct function *f;

    if (out_index == NULL)
    {
        return CAT89_INVALID;
    }
    *out_index = 0;
    if (context(category) == NULL || !cat89_owns_mor(category, mor))
    {
        return CAT89_INVALID;
    }
    f = function_of(mor);
    if (index >= f->dom->size)
    {
        return CAT89_DOMAIN;
    }
    *out_index = f->map[index];
    return CAT89_OK;
}

int cat89_priv_finset_is_category(const cat89_category *category)
{
    return context(category) != NULL;
}
