#ifndef CAT89_SOLVER_HIGHS_H
#define CAT89_SOLVER_HIGHS_H

#include <cat89/optimization.h>

/* Optional HiGHS LP/MILP provider. ctx must be NULL.
 * No external solver types enter this public header. */
cat89_status cat89_solver_highs_run(void *ctx,
    const cat89_opt_problem *problem, const cat89_opt_options *options,
    double *x, cat89_opt_result *result);

#endif
