#include <cat89/game_search.h>
#include <stdlib.h>
#include <string.h>

cat89_status cat89_game_evaluate(const cat89_game_problem *p,
    const cat89_game_state *s, double *v, size_t n)
{
    cat89_status st;
    size_t i;
    double sum = 0.0;
    if (!p || !p->game || !p->evaluate || !s || !v ||
        n != p->game->player_count)
        return CAT89_INVALID;
    st = p->evaluate(p->evaluate_ctx, s, v, n);
    if (st != CAT89_OK)
        return st;
    for (i = 0; i < n; ++i)
    {
        if (!(v[i] >= p->game->min_utility && v[i] <= p->game->max_utility))
            return CAT89_CALLBACK;
        sum += v[i];
    }
    if (p->game->zero_sum && !(sum >= -1e-9 && sum <= 1e-9))
        return CAT89_CALLBACK;
    return CAT89_OK;
}

cat89_status cat89_game_search(const cat89_game_problem *p,
    cat89_game_solver solver, void *ctx,
    const cat89_game_search_options *o, cat89_game_search_result *r)
{
    cat89_game_search_result candidate;
    cat89_game_action *actions;
    size_t n, count, i;
    cat89_status st;
    if (!r)
        return CAT89_INVALID;
    memset(r, 0, sizeof(*r));
    if (!p || !p->root || !p->evaluate || !solver || !o)
        return CAT89_INVALID;
    st = cat89_game_actions(p->game, p->root, NULL, 0, &n);
    if (st != CAT89_OK)
        return st;
    if (!n)
        return CAT89_NOT_FOUND;
    if (n > (size_t)-1 / sizeof(*actions))
        return CAT89_NOMEM;
    actions = malloc(n * sizeof(*actions));
    if (!actions)
        return CAT89_NOMEM;
    st = cat89_game_actions(p->game, p->root, actions, n, &count);
    if (st == CAT89_OK && count != n)
        st = CAT89_CALLBACK;
    memset(&candidate, 0, sizeof(candidate));
    if (st == CAT89_OK)
        st = solver(ctx, p, o, &candidate);
    if (st == CAT89_OK)
    {
        for (i = 0; i < n && actions[i] != candidate.action; ++i)
            ;
        if (i == n || (candidate.exact != 0 && candidate.exact != 1) ||
            (candidate.has_value != 0 && candidate.has_value != 1) ||
            (candidate.has_nodes != 0 && candidate.has_nodes != 1) ||
            (candidate.exact && !candidate.has_value) ||
            (candidate.has_value &&
             !(candidate.value >= p->game->min_utility &&
               candidate.value <= p->game->max_utility)))
            st = CAT89_CALLBACK;
    }
    free(actions);
    if (st == CAT89_OK)
        *r = candidate;
    return st;
}
