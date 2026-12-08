#ifndef CAT89_OPENOPT_H
#define CAT89_OPENOPT_H

#include <cat89/optimization.h>

/* Compose two optimization problems by equating corresponding boundary
 * variables. Output variable order is left then right; internal variables
 * remain available for witness reconstruction. Offsets and objectives add.
 * Equal objective senses are required. Repeated ports are permitted.
 * Zero ports gives the independent monoidal product. This is an extended
 * formulation of variable identification, not a canonical quotient. */
cat89_status cat89_openopt_glue(const cat89_opt_problem *left,
    const cat89_opt_problem *right, size_t ports, const size_t *left_ports,
    const size_t *right_ports, const cat89_allocator *allocator,
    cat89_opt_problem **out);

#endif
