#include <cat89/extension.h>
#include <test.h>

int cat89_test_failures = 0;

static const char token_a = 0;
static const char token_b = 0;

static cat89_status endpoint(void *ctx, const cat89_mor *m,
                             const cat89_obj **out)
{
    (void)ctx;
    (void)m;
    *out = NULL;
    return CAT89_INVALID;
}

static cat89_status identity(void *ctx, const cat89_obj *o, cat89_mor **out)
{
    (void)ctx;
    (void)o;
    *out = NULL;
    return CAT89_INVALID;
}

static cat89_status compose(void *ctx, const cat89_mor *g,
                            const cat89_mor *f, cat89_mor **out)
{
    (void)g;
    (void)f;
    return identity(ctx, NULL, out);
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    (void)ctx;
    (void)a;
    (void)b;
    return 0;
}

static int owns_obj(void *ctx, const cat89_obj *o)
{
    return same(ctx, o, o);
}

static int owns_mor(void *ctx, const cat89_mor *m)
{
    (void)ctx;
    (void)m;
    return 0;
}

static cat89_status retain(void *ctx, cat89_mor *m)
{
    (void)ctx;
    (void)m;
    return CAT89_INVALID;
}

static void release(void *ctx, cat89_mor *m)
{
    (void)ctx;
    (void)m;
}

static void destroy(void *ctx)
{
    if (ctx != NULL)
    {
        int *count = ctx;
        ++*count;
    }
}

static const cat89_category_ops ops = {
    endpoint, endpoint, identity, compose, same,
    retain, release, owns_obj, owns_mor, destroy};

static void test_tokens(void)
{
    cat89_category *a = NULL;
    cat89_category *b = NULL;
    cat89_category *plain = NULL;
    void *ctx = NULL;
    int x = 0;
    int y = 0;

    T_STATUS(cat89_extension_category_new(&ops, &x, &token_a, NULL, &a),
             CAT89_OK);
    T_STATUS(cat89_extension_category_new(&ops, &y, &token_a, NULL, &b),
             CAT89_OK);
    T_STATUS(cat89_category_new(&ops, NULL, NULL, &plain), CAT89_OK);
    T_STATUS(cat89_extension_category_context(a, &token_a, &ctx), CAT89_OK);
    T_ASSERT(ctx == &x);
    T_STATUS(cat89_extension_category_context(b, &token_a, &ctx), CAT89_OK);
    T_ASSERT(ctx == &y);
    T_STATUS(cat89_extension_category_context(a, &token_b, &ctx),
             CAT89_DOMAIN);
    T_ASSERT(ctx == NULL);
    ctx = &x;
    T_STATUS(cat89_extension_category_context(plain, &token_a, &ctx),
             CAT89_DOMAIN);
    T_ASSERT(ctx == NULL);
    T_STATUS(cat89_extension_category_context(a, NULL, &ctx), CAT89_INVALID);
    T_STATUS(cat89_extension_category_context(NULL, &token_a, &ctx),
             CAT89_INVALID);
    T_STATUS(cat89_extension_category_context(a, &token_a, NULL),
             CAT89_INVALID);
    T_STATUS(cat89_category_retain(a), CAT89_OK);
    cat89_category_release(a);
    T_EQ_UL(x, 0);
    cat89_category_release(a);
    cat89_category_release(b);
    cat89_category_release(plain);
    T_EQ_UL(x, 1);
    T_EQ_UL(y, 1);
}

static void test_invalid_and_null_context(void)
{
    cat89_category *c = NULL;
    int count = 0;
    void *ctx = &count;

    T_STATUS(cat89_extension_category_new(&ops, &count, NULL, NULL, &c),
             CAT89_INVALID);
    T_ASSERT(c == NULL);
    T_STATUS(cat89_extension_category_new(NULL, &count, &token_a, NULL, &c),
             CAT89_INVALID);
    T_ASSERT(c == NULL);
    T_STATUS(cat89_extension_category_new(&ops, &count, &token_a, NULL, NULL),
             CAT89_INVALID);
    T_EQ_UL(count, 0);
    T_STATUS(cat89_extension_category_new(&ops, NULL, &token_a, NULL, &c),
             CAT89_OK);
    T_STATUS(cat89_extension_category_context(c, &token_a, &ctx), CAT89_OK);
    T_ASSERT(ctx == NULL);
    cat89_category_release(c);
}

int main(void)
{
    T_START();
    test_tokens();
    test_invalid_and_null_context();
    return T_END() ? 0 : 1;
}
