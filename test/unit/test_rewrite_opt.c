#include <cat89/rewrite_opt.h>
#include <cat89/acset.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static void test_delete_use(void)
{
    cat89_presentation *schema = NULL;
    cat89_category *c = NULL;
    const cat89_obj *empty;
    const cat89_obj *one;
    const cat89_obj *two;
    const cat89_obj *after;
    size_t remaining;
    cat89_rewriting_candidate bad[2];
    size_t sizes[1] = {0};
    size_t component;
    cat89_mor *left = NULL;
    cat89_mor *right = NULL;
    cat89_mor *keep = NULL;
    cat89_mor *m0 = NULL;
    cat89_mor *m1 = NULL;
    cat89_rewriting_candidate cand[3];
    const double weights[3] = {3.0, 2.0, 4.0};
    double x[3] = {1.0, 1.0, 0.0};
    cat89_opt_problem *p = NULL;
    double value;
    int valid;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
#endif
    T_STATUS(cat89_presentation_new(1, 0, NULL, 0, NULL, NULL, &schema),
        CAT89_OK);
    T_STATUS(cat89_acset_category_new(schema, NULL, NULL, 1, NULL, &c, NULL),
        CAT89_OK);
    T_STATUS(cat89_acset_obj(c, sizes, 1, NULL, 0, &empty), CAT89_OK);
    sizes[0] = 1;
    T_STATUS(cat89_acset_obj(c, sizes, 1, NULL, 0, &one), CAT89_OK);
    sizes[0] = 2;
    T_STATUS(cat89_acset_obj(c, sizes, 1, NULL, 0, &two), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, empty, one, NULL, 0, &left), CAT89_OK);
    T_STATUS(cat89_identity(c, empty, &right), CAT89_OK);
    T_STATUS(cat89_identity(c, one, &keep), CAT89_OK);
    component = 0;
    T_STATUS(cat89_acset_mor(c, one, two, &component, 1, &m0), CAT89_OK);
    component = 1;
    T_STATUS(cat89_acset_mor(c, one, two, &component, 1, &m1), CAT89_OK);
    cand[0].left = left;
    cand[0].right = right;
    cand[0].match = m0;
    cand[1].left = left;
    cand[1].right = right;
    cand[1].match = m1;
    cand[2].left = keep;
    cand[2].right = keep;
    cand[2].match = m0;
    T_STATUS(cat89_rewriting_check(c, &cand[0], NULL), CAT89_OK);
    T_STATUS(cat89_rewriting_parallel_independent(c, &cand[0], &cand[1],
        NULL, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_rewriting_parallel_independent(c, &cand[0], &cand[2],
        NULL, &valid), CAT89_OK);
    T_ASSERT(!valid);
    T_STATUS(cat89_rewrite_opt_model(c, 3, cand, weights, 0, NULL, NULL, &p),
        CAT89_OK);
    T_EQ_UL(cat89_opt_row_count(p), 1);
    T_STATUS(cat89_opt_validate(p, x, 3, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 5.0);
    x[2] = 1.0;
    T_STATUS(cat89_opt_validate(p, x, 3, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL,
        x, 3, &result, &value), CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && value > 5.999999 && value < 6.000001);
    T_ASSERT(x[0] < 1e-6 && x[1] > 0.999999 && x[2] > 0.999999);
#endif
    T_STATUS(cat89_rewriting_batch(c, two, 2, cand, NULL, &after), CAT89_OK);
    T_STATUS(cat89_acset_size(c, after, 0, &remaining), CAT89_OK);
    T_EQ_UL(remaining, 0);
    T_STATUS(cat89_acset_size(c, two, 0, &remaining), CAT89_OK);
    T_EQ_UL(remaining, 2);
    T_STATUS(cat89_rewriting_batch(c, two, 2, cand + 1, NULL, &after), CAT89_OK);
    T_STATUS(cat89_acset_size(c, after, 0, &remaining), CAT89_OK);
    T_EQ_UL(remaining, 1);
    bad[0] = cand[0];
    bad[1] = cand[2];
    T_STATUS(cat89_rewriting_batch(c, two, 2, bad, NULL, &after), CAT89_DOMAIN);
    T_ASSERT(after == NULL);
    T_STATUS(cat89_rewriting_batch(c, two, 0, NULL, NULL, &after), CAT89_OK);
    T_ASSERT(cat89_obj_same(c, after, two));
    cat89_opt_release(p);
    cat89_mor_release(c, m1);
    cat89_mor_release(c, m0);
    cat89_mor_release(c, keep);
    cat89_mor_release(c, right);
    cat89_mor_release(c, left);
    cat89_category_release(c);
    cat89_presentation_release(schema);
}

int main(void)
{
    T_START();
    test_delete_use();
    return T_END() ? 0 : 1;
}
