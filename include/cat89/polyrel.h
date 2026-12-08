#ifndef CAT89_POLYREL_H
#define CAT89_POLYREL_H

#include <cat89/openopt.h>

/* A polyhedral relation is an open continuous feasibility model; hidden
 * variables are existential. The constructor rejects nonzero objectives,
 * integer variables and quadratic terms. It returns an ordinary openopt
 * object, usable with openopt composition and tensor. */
cat89_status cat89_polyrel_new(const cat89_opt_problem *model,
    size_t inputs, const size_t *input, size_t outputs, const size_t *output,
    const cat89_allocator *allocator, cat89_openopt **out);

/* One sparse row per output coordinate of y = Ax + b. Strictly increasing
 * input indices; finite nonzero coefficients; offset may be zero.
 * A linear map is the special case b=0 in every row. */
typedef struct cat89_polyrel_affine_row
{
    size_t count;
    const size_t *columns;
    const double *values;
    double offset;
} cat89_polyrel_affine_row;

cat89_status cat89_polyrel_affine(size_t inputs, size_t outputs,
    const cat89_polyrel_affine_row *rows, const cat89_allocator *allocator,
    cat89_openopt **out);

/* Produce a closed feasibility problem with boundary fixed to x and y.
 * Repeated ports generate separate equalities (incompatible values make
 * the model infeasible). Caller owns the resulting problem. */
cat89_status cat89_polyrel_membership(const cat89_openopt *relation,
    const double *x, size_t nx, const double *y, size_t ny,
    const cat89_allocator *allocator, cat89_opt_problem **out);

#endif
