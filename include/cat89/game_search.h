#ifndef CAT89_GAME_SEARCH_H
#define CAT89_GAME_SEARCH_H

#include <cat89.h>
#include <cat89/game.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef cat89_status (*cat89_game_evaluator)(void *ctx,
    const cat89_game_state *state, double *values, size_t count);

typedef struct cat89_game_problem
{
    const cat89_game *game;
    const cat89_game_state *root;
    cat89_game_evaluator evaluate;
    void *evaluate_ctx;
} cat89_game_problem;

/* Zero means unspecified for a budget. A provider must reject a nonzero
 * unsupported budget. Depth counts individual actions, not full turns.
 * V1 searches from the current player's perspective.
 */
typedef struct cat89_game_search_options
{
    size_t depth;
    size_t simulations;
    size_t node_limit;
    size_t seed;
} cat89_game_search_options;

typedef struct cat89_game_search_result
{
    cat89_game_action action;
    double value;
    int exact;
    int has_value;
    int has_nodes;
    size_t nodes;
} cat89_game_search_result;

typedef cat89_status (*cat89_game_solver)(void *ctx,
    const cat89_game_problem *, const cat89_game_search_options *,
    cat89_game_search_result *);

cat89_status cat89_game_search(const cat89_game_problem *problem,
    cat89_game_solver solver, void *ctx,
    const cat89_game_search_options *options, cat89_game_search_result *result);

/* Evaluate nonterminal state; require finite values in the utility range. */
cat89_status cat89_game_evaluate(const cat89_game_problem *problem,
    const cat89_game_state *state, double *values, size_t count);

#ifdef __cplusplus
}
#endif
#endif
