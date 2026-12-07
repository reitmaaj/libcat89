#include "cat89_priv.h"
#include <cat89/monoidal.h>
#include <cat89/product.h>

struct cat89_monoidal
{
    unsigned long refs;
    cat89_allocator allocator;
    cat89_functor *tensor;
    const cat89_obj *unit;
};

cat89_status cat89_monoidal_new(cat89_functor *tensor,
                               const cat89_obj *unit,
                               const cat89_allocator *allocator,
                               cat89_monoidal **out)
{
    cat89_monoidal *m;
    cat89_category *c;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    c = cat89_functor_target(tensor);
    if (!cat89_owns_obj(c, unit) ||
        !cat89_priv_product_is_square(cat89_functor_source(tensor), c))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_functor_retain(tensor);
    if (st != CAT89_OK)
    {
        return st;
    }
    m = cat89_priv_alloc(allocator, sizeof(*m));
    if (m == NULL)
    {
        cat89_functor_release(tensor);
        return CAT89_NOMEM;
    }
    m->refs = 1;
    m->allocator = *allocator;
    m->tensor = tensor;
    m->unit = unit;
    *out = m;
    return CAT89_OK;
}

cat89_status cat89_monoidal_retain(cat89_monoidal *m)
{
    return m == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&m->refs);
}

void cat89_monoidal_release(cat89_monoidal *m)
{
    if (m != NULL && cat89_priv_ref_dec(&m->refs))
    {
        cat89_functor_release(m->tensor);
        cat89_priv_free(&m->allocator, m);
    }
}

cat89_category *cat89_monoidal_category(const cat89_monoidal *m)
{
    return m == NULL ? NULL : cat89_functor_target(m->tensor);
}

cat89_functor *cat89_monoidal_tensor(const cat89_monoidal *m)
{
    return m == NULL ? NULL : m->tensor;
}

const cat89_obj *cat89_monoidal_unit(const cat89_monoidal *m)
{
    return m == NULL ? NULL : m->unit;
}

cat89_status cat89_monoidal_tensor_obj(const cat89_monoidal *m,
                                      const cat89_obj *a,
                                      const cat89_obj *b,
                                      const cat89_obj **out)
{
    const cat89_obj *pair;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (m == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_product_obj_new(cat89_functor_source(m->tensor), a, b, &pair);
    if (st != CAT89_OK)
    {
        return st;
    }
    return cat89_functor_map_obj(m->tensor, pair, out);
}

cat89_status cat89_monoidal_tensor_mor(const cat89_monoidal *m,
                                      cat89_mor *f, cat89_mor *g,
                                      cat89_mor **out)
{
    cat89_category *source;
    cat89_mor *pair;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (m == NULL)
    {
        return CAT89_INVALID;
    }
    source = cat89_functor_source(m->tensor);
    st = cat89_product_mor_new(source, f, g, &pair);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = cat89_functor_map_mor(m->tensor, pair, out);
    cat89_mor_release(source, pair);
    return st;
}

cat89_status cat89_monoidal_check_obj(const cat89_monoidal *m,
                                     const cat89_obj *a,
                                     const cat89_obj *b,
                                     const cat89_obj *c, int *out)
{
    const cat89_obj *left;
    const cat89_obj *right;
    const cat89_obj *ab;
    const cat89_obj *bc;
    cat89_category *category;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    category = cat89_monoidal_category(m);
    if (!cat89_owns_obj(category, a) || !cat89_owns_obj(category, b) ||
        !cat89_owns_obj(category, c))
    {
        return CAT89_INVALID;
    }
    st = cat89_monoidal_tensor_obj(m, m->unit, a, &left);
    if (st != CAT89_OK || !cat89_obj_same(category, left, a))
    {
        return st;
    }
    st = cat89_monoidal_tensor_obj(m, a, m->unit, &right);
    if (st != CAT89_OK || !cat89_obj_same(category, right, a))
    {
        return st;
    }
    st = cat89_monoidal_tensor_obj(m, a, b, &ab);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(m, b, c, &bc);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(m, ab, c, &left);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(m, a, bc, &right);
    }
    if (st == CAT89_OK)
    {
        *out = cat89_obj_same(category, left, right);
    }
    return st;
}

static cat89_status unit_mor(const cat89_monoidal *m, const cat89_eq *eq,
                             cat89_mor *f, int *out)
{
    cat89_category *c = cat89_monoidal_category(m);
    cat89_mor *id = NULL;
    cat89_mor *left = NULL;
    cat89_mor *right = NULL;
    cat89_status st;

    st = cat89_identity(c, m->unit, &id);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, id, f, &left);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, left, f, out);
    }
    if (st == CAT89_OK && *out)
    {
        *out = 0;
        st = cat89_monoidal_tensor_mor(m, f, id, &right);
        if (st == CAT89_OK)
        {
            st = cat89_mor_equal(eq, right, f, out);
        }
    }
    cat89_mor_release(c, id);
    cat89_mor_release(c, left);
    cat89_mor_release(c, right);
    return st;
}

cat89_status cat89_monoidal_check_mor(const cat89_monoidal *m,
                                     const cat89_eq *eq, cat89_mor *f,
                                     cat89_mor *g, cat89_mor *h, int *out)
{
    cat89_category *c = cat89_monoidal_category(m);
    cat89_mor *fg = NULL;
    cat89_mor *gh = NULL;
    cat89_mor *left = NULL;
    cat89_mor *right = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (c == NULL || cat89_eq_category(eq) != c ||
        !cat89_owns_mor(c, f) || !cat89_owns_mor(c, g) ||
        !cat89_owns_mor(c, h))
    {
        return CAT89_INVALID;
    }
    st = unit_mor(m, eq, f, out);
    if (st != CAT89_OK || !*out)
    {
        return st;
    }
    *out = 0;
    st = cat89_monoidal_tensor_mor(m, f, g, &fg);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, g, h, &gh);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, fg, h, &left);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, f, gh, &right);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, left, right, out);
    }
    cat89_mor_release(c, fg);
    cat89_mor_release(c, gh);
    cat89_mor_release(c, left);
    cat89_mor_release(c, right);
    return st;
}
