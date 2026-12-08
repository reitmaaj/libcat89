#ifndef CAT89_SOLVER_HIGHS_H
#define CAT89_SOLVER_HIGHS_H

#include <cat89/optimization.h>

/* Optional HiGHS LP/MILP provider. ctx must be NULL.
 * No external solver types enter this public header. */
cat89_status cat89_solver_highs_run(void *ctx,
    const cat89_opt_problem *problem, const cat89_opt_options *options,
    double *x, cat89_opt_result *result);

/* Provider-specific numerical diagnostics. Dual arrays, when requested,
 * contain reduced costs and row duals in HiGHS's objective convention.
 * No exact certificate is implied. A MIP solution has no LP duals.
 * The bound/gap are provider reports, not independently verified. */
typedef struct cat89_solver_highs_info
{
    int has_dual;
    int has_bound;
    int has_gap;
    double bound;
    double relative_gap;
    int time_limit;
} cat89_solver_highs_info;

/* Optional complete feasible primal warm start. A NULL start with count
 * zero disables it. A non-NULL start must match the column count.
 * Optional dual buffers must match dimensions; absent buffers use NULL
 * and zero count. Outputs remain unchanged on operational failure except
 * result=UNKNOWN and zeroed info. Dual buffers change only on has_dual.
 * This is a fresh-context warm start, not persistent basis reuse. */
cat89_status cat89_solver_highs_solve(const cat89_opt_problem *problem,
    const cat89_opt_options *options, const double *start, size_t start_count,
    double *x, size_t count, cat89_opt_result *result, double *objective,
    double *column_dual, size_t column_count, double *row_dual,
    size_t row_count, cat89_solver_highs_info *info);

#endif
