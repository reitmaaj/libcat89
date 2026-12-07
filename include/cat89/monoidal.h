#ifndef CAT89_MONOIDAL_H
#define CAT89_MONOIDAL_H

#include <cat89.h>
#include <cat89/functor.h>

/* Strict monoidal structure: tensor is a functor C x C -> C, where
 * its source is a libcat89 product category. Strict unit and associativity
 * are contracts; equality is only required by the explicit checkers. */
typedef struct cat89_monoidal cat89_monoidal;

cat89_status cat89_monoidal_new(cat89_functor *tensor,
                               const cat89_obj *unit,
                               const cat89_allocator *allocator,
                               cat89_monoidal **out);
cat89_status cat89_monoidal_retain(cat89_monoidal *monoidal);
void cat89_monoidal_release(cat89_monoidal *monoidal);
cat89_category *cat89_monoidal_category(const cat89_monoidal *monoidal);
cat89_functor *cat89_monoidal_tensor(const cat89_monoidal *monoidal);
const cat89_obj *cat89_monoidal_unit(const cat89_monoidal *monoidal);

cat89_status cat89_monoidal_tensor_obj(const cat89_monoidal *monoidal,
                                      const cat89_obj *a,
                                      const cat89_obj *b,
                                      const cat89_obj **out);
cat89_status cat89_monoidal_tensor_mor(const cat89_monoidal *monoidal,
                                      cat89_mor *f, cat89_mor *g,
                                      cat89_mor **out);

/* Local witnesses for strict associativity and unit laws. Tensor
 * functoriality is checked with the existing functor checkers. */
cat89_status cat89_monoidal_check_obj(const cat89_monoidal *monoidal,
                                     const cat89_obj *a,
                                     const cat89_obj *b,
                                     const cat89_obj *c, int *out_valid);
cat89_status cat89_monoidal_check_mor(const cat89_monoidal *monoidal,
                                     const cat89_eq *eq, cat89_mor *f,
                                     cat89_mor *g, cat89_mor *h,
                                     int *out_valid);

#endif /* CAT89_MONOIDAL_H */
