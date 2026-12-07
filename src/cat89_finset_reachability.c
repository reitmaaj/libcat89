#include "cat89_priv.h"
#include <cat89/finset_reachability.h>
#include <cat89/finset.h>

#define INF ((size_t)-1)

struct cat89_finset_reachability
{
    cat89_allocator allocator;
    cat89_category *category;
    const cat89_obj *vertices;
    const cat89_obj *edges;
    const cat89_obj *truth;
    size_t n, m;
    size_t *source, *target, *offset, *incoming;
    size_t *seed, *enabled, *next_seed, *next_enabled, *distance;
    size_t *queue;
    unsigned char *queued;
    size_t head, tail, count;
    int valid;
};

static cat89_status array(const cat89_allocator *a, size_t n, size_t width,
                          void **out)
{
    size_t bytes;
    cat89_status st = cat89_priv_size_mul(n, width, &bytes);
    *out = NULL;
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_priv_alloc(a, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

void cat89_finset_reachability_release(cat89_finset_reachability *r)
{
    cat89_allocator a;
    if (r == NULL)
    {
        return;
    }
    a = r->allocator;
    cat89_priv_free(&a, r->source);
    cat89_priv_free(&a, r->target);
    cat89_priv_free(&a, r->offset);
    cat89_priv_free(&a, r->incoming);
    cat89_priv_free(&a, r->seed);
    cat89_priv_free(&a, r->enabled);
    cat89_priv_free(&a, r->next_seed);
    cat89_priv_free(&a, r->next_enabled);
    cat89_priv_free(&a, r->distance);
    cat89_priv_free(&a, r->queue);
    cat89_priv_free(&a, r->queued);
    cat89_category_release(r->category);
    cat89_priv_free(&a, r);
}

static cat89_status arrays(cat89_finset_reachability *r)
{
    size_t i, count;
    size_t **slots[10];
    void *p;
    cat89_status st;
    slots[0] = &r->source;
    slots[1] = &r->target;
    slots[2] = &r->incoming;
    slots[3] = &r->enabled;
    slots[4] = &r->next_enabled;
    slots[5] = &r->seed;
    slots[6] = &r->next_seed;
    slots[7] = &r->distance;
    slots[8] = &r->queue;
    slots[9] = &r->offset;
    for (i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i)
    {
        count = i < 5 ? r->m : r->n;
        if (i == 9)
        {
            st = cat89_priv_size_add(count, 1, &count);
            if (st != CAT89_OK)
            {
                return st;
            }
        }
        st = array(&r->allocator, count, sizeof(size_t), &p);
        if (st != CAT89_OK)
        {
            return st;
        }
        *slots[i] = p;
    }
    st = array(&r->allocator, r->n, sizeof(unsigned char), &p);
    r->queued = p;
    return st;
}

static void index_edges(cat89_finset_reachability *r)
{
    size_t e, v;
    memset(r->offset, 0, (r->n + 1) * sizeof(size_t));
    for (e = 0; e < r->m; ++e)
    {
        ++r->offset[r->target[e] + 1];
    }
    for (v = 0; v < r->n; ++v)
    {
        r->offset[v + 1] += r->offset[v];
        r->queue[v] = r->offset[v];
    }
    for (e = 0; e < r->m; ++e)
    {
        r->incoming[r->queue[r->target[e]]++] = e;
    }
}

static cat89_status setup(cat89_finset_reachability *r,
                          const cat89_mor *s, const cat89_mor *t)
{
    const cat89_obj *a, *b;
    cat89_status st;
    st = cat89_dom(r->category, s, &r->edges);
    if (st == CAT89_OK)
        st = cat89_cod(r->category, s, &r->vertices);
    if (st == CAT89_OK)
        st = cat89_dom(r->category, t, &a);
    if (st == CAT89_OK)
        st = cat89_cod(r->category, t, &b);
    if (st != CAT89_OK)
        return st;
    if (!cat89_obj_same(r->category, a, r->edges) ||
        !cat89_obj_same(r->category, b, r->vertices))
        return CAT89_DOMAIN;
    st = cat89_finset_cardinality(r->category, r->vertices, &r->n);
    if (st == CAT89_OK)
        st = cat89_finset_cardinality(r->category, r->edges, &r->m);
    if (st == CAT89_OK)
        st = cat89_finset_obj(r->category, 2, &r->truth);
    if (st == CAT89_OK)
        st = arrays(r);
    if (st == CAT89_OK)
        st = cat89_finset_copy(r->category, s, r->source, r->m);
    if (st == CAT89_OK)
        st = cat89_finset_copy(r->category, t, r->target, r->m);
    if (st == CAT89_OK)
        index_edges(r);
    return st;
}

cat89_status cat89_finset_reachability_new(
    cat89_category *category, const cat89_mor *source,
    const cat89_mor *target, const cat89_allocator *allocator,
    cat89_finset_reachability **out)
{
    cat89_finset_reachability *r;
    cat89_status st;
    if (out == NULL)
        return CAT89_INVALID;
    *out = NULL;
    if (!cat89_priv_finset_is_category(category))
        return CAT89_INVALID;
    if (allocator == NULL)
        allocator = cat89_allocator_default();
    if (allocator->alloc == NULL || allocator->realloc == NULL ||
        allocator->free == NULL)
        return CAT89_INVALID;
    r = cat89_priv_alloc(allocator, sizeof(*r));
    if (r == NULL)
        return CAT89_NOMEM;
    /* Use explicit initialization via C89 aggregate assignment. */
    {
        static const cat89_finset_reachability zero = {0};
        *r = zero;
    }
    r->allocator = *allocator;
    st = cat89_category_retain(category);
    if (st != CAT89_OK)
    {
        cat89_priv_free(allocator, r);
        return st;
    }
    r->category = category;
    st = setup(r, source, target);
    if (st != CAT89_OK)
    {
        cat89_finset_reachability_release(r);
        return st;
    }
    *out = r;
    return CAT89_OK;
}

static cat89_status predicate(cat89_finset_reachability *r,
                              const cat89_mor *m, const cat89_obj *domain,
                              size_t *values, size_t count)
{
    const cat89_obj *a, *b;
    cat89_status st = cat89_dom(r->category, m, &a);
    if (st == CAT89_OK)
        st = cat89_cod(r->category, m, &b);
    if (st != CAT89_OK)
        return st;
    if (!cat89_obj_same(r->category, a, domain) ||
        !cat89_obj_same(r->category, b, r->truth))
        return CAT89_DOMAIN;
    return cat89_finset_copy(r->category, m, values, count);
}

static void enqueue(cat89_finset_reachability *r, size_t v)
{
    if (!r->queued[v])
    {
        r->queued[v] = 1;
        r->queue[r->tail] = v;
        r->tail = (r->tail + 1) % r->n;
        ++r->count;
    }
}

static size_t dequeue(cat89_finset_reachability *r)
{
    size_t v = r->queue[r->head];
    r->head = (r->head + 1) % r->n;
    --r->count;
    r->queued[v] = 0;
    return v;
}

static void relax(cat89_finset_reachability *r, size_t e)
{
    size_t from = r->source[e], to = r->target[e];
    size_t d = r->distance[to];
    if (r->next_enabled[e] && d != INF && d + 1 < r->distance[from])
    {
        r->distance[from] = d + 1;
        enqueue(r, from);
    }
}

static void propagate(cat89_finset_reachability *r)
{
    size_t v, k;
    while (r->count != 0)
    {
        v = dequeue(r);
        for (k = r->offset[v]; k < r->offset[v + 1]; ++k)
        {
            relax(r, r->incoming[k]);
        }
    }
}

static int recompute(const cat89_finset_reachability *r)
{
    size_t e;
    if (!r->valid || memcmp(r->seed, r->next_seed,
                           r->n * sizeof(size_t)) != 0)
        return 1;
    for (e = 0; e < r->m; ++e)
    {
        if (r->enabled[e] && !r->next_enabled[e])
            return 1;
    }
    return 0;
}

static void solve(cat89_finset_reachability *r)
{
    size_t i;
    r->head = r->tail = r->count = 0;
    memset(r->queued, 0, r->n);
    if (recompute(r))
    {
        for (i = 0; i < r->n; ++i)
        {
            r->distance[i] = r->next_seed[i] ? 0 : INF;
            if (r->next_seed[i])
                enqueue(r, i);
        }
    }
    else
    {
        for (i = 0; i < r->m; ++i)
        {
            if (!r->enabled[i] && r->next_enabled[i])
                relax(r, i);
        }
    }
    propagate(r);
    memcpy(r->seed, r->next_seed, r->n * sizeof(size_t));
    memcpy(r->enabled, r->next_enabled, r->m * sizeof(size_t));
    r->valid = 1;
}

cat89_status cat89_finset_reachability_update(
    cat89_finset_reachability *r, const cat89_mor *seed,
    const cat89_mor *enabled, size_t *distance, size_t length)
{
    cat89_status st;
    if (r == NULL)
        return CAT89_INVALID;
    if (length != r->n || (length != 0 && distance == NULL))
        return CAT89_DOMAIN;
    st = predicate(r, seed, r->vertices, r->next_seed, r->n);
    if (st == CAT89_OK)
        st = predicate(r, enabled, r->edges, r->next_enabled, r->m);
    if (st != CAT89_OK)
        return st;
    solve(r);
    if (length != 0)
        memcpy(distance, r->distance, length * sizeof(size_t));
    return CAT89_OK;
}
