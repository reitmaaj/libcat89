#include "cat89_priv.h"
#include <cat89/symmetric.h>

struct cat89_symmetric
{
    unsigned long refs;
    cat89_allocator allocator;
    cat89_monoidal *monoidal;
    cat89_symmetric_ops ops;
    void *ctx;
};

cat89_status cat89_symmetric_new(cat89_monoidal *m,
                                const cat89_symmetric_ops *ops, void *ctx,
                                const cat89_allocator *allocator,
                                cat89_symmetric **out)
{
    cat89_symmetric *s;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (m == NULL || ops == NULL || ops->swap == NULL)
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_monoidal_retain(m);
    if (st != CAT89_OK)
    {
        return st;
    }
    s = cat89_priv_alloc(allocator, sizeof(*s));
    if (s == NULL)
    {
        cat89_monoidal_release(m);
        return CAT89_NOMEM;
    }
    s->refs = 1;
    s->allocator = *allocator;
    s->monoidal = m;
    s->ops = *ops;
    s->ctx = ctx;
    *out = s;
    return CAT89_OK;
}

cat89_status cat89_symmetric_retain(cat89_symmetric *s)
{
    return s == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&s->refs);
}

void cat89_symmetric_release(cat89_symmetric *s)
{
    if (s != NULL && cat89_priv_ref_dec(&s->refs))
    {
        if (s->ops.destroy != NULL)
        {
            s->ops.destroy(s->ctx);
        }
        cat89_monoidal_release(s->monoidal);
        cat89_priv_free(&s->allocator, s);
    }
}

cat89_monoidal *cat89_symmetric_monoidal(const cat89_symmetric *s)
{
    return s == NULL ? NULL : s->monoidal;
}

cat89_status cat89_symmetric_swap(const cat89_symmetric *s,
                                 const cat89_obj *a, const cat89_obj *b,
                                 cat89_mor **out)
{
    cat89_category *c;
    const cat89_obj *ab;
    const cat89_obj *ba;
    const cat89_obj *dom;
    const cat89_obj *cod;
    cat89_mor *f = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (s == NULL)
    {
        return CAT89_INVALID;
    }
    c = cat89_monoidal_category(s->monoidal);
    st = cat89_monoidal_tensor_obj(s->monoidal, a, b, &ab);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(s->monoidal, b, a, &ba);
    }
    if (st == CAT89_OK)
    {
        st = s->ops.swap(s->ctx, a, b, &f);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(c, f, &dom);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(c, f, &cod);
    }
    if (st == CAT89_OK &&
        (!cat89_obj_same(c, ab, dom) || !cat89_obj_same(c, ba, cod)))
    {
        st = CAT89_DOMAIN;
    }
    if (st != CAT89_OK)
    {
        cat89_mor_release(c, f);
        return st;
    }
    *out = f;
    return CAT89_OK;
}

cat89_status cat89_symmetric_check_involution(
    const cat89_symmetric *s, const cat89_eq *eq,
    const cat89_obj *a, const cat89_obj *b, int *out)
{
    cat89_category *c;
    cat89_mor *f = NULL;
    cat89_mor *g = NULL;
    cat89_mor *gf = NULL;
    cat89_mor *id = NULL;
    const cat89_obj *dom;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    c = cat89_monoidal_category(cat89_symmetric_monoidal(s));
    if (c == NULL || cat89_eq_category(eq) != c)
    {
        return CAT89_INVALID;
    }
    st = cat89_symmetric_swap(s, a, b, &f);
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_swap(s, b, a, &g);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, g, f, &gf);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(c, f, &dom);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(c, dom, &id);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, gf, id, out);
    }
    cat89_mor_release(c, f);
    cat89_mor_release(c, g);
    cat89_mor_release(c, gf);
    cat89_mor_release(c, id);
    return st;
}
