#include <cat89/polyrel.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static void test_affine_compose(void)
{
    size_t col = 0;
    double a = 2.0;
    double b = 3.0;
    cat89_polyrel_affine_row fr = {1, NULL, NULL, 1.0};
    cat89_polyrel_affine_row gr = {1, NULL, NULL, 4.0};
    cat89_openopt *f = NULL;
    cat89_openopt *g = NULL;
    cat89_openopt *h = NULL;
    cat89_openopt *id = NULL;
    cat89_openopt *tensor = NULL;
    cat89_opt_problem *p = NULL;
    double x = 2.0;
    double y = 19.0;
    double witness[4] = {2.0, 5.0, 5.0, 19.0};
    double value;
    int valid;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
#endif
    fr.columns = &col;
    fr.values = &a;
    gr.columns = &col;
    gr.values = &b;
    T_STATUS(cat89_polyrel_affine(1, 1, &fr, NULL, &f), CAT89_OK);
    T_STATUS(cat89_polyrel_affine(1, 1, &gr, NULL, &g), CAT89_OK);
    T_STATUS(cat89_openopt_compose(g, f, NULL, &h), CAT89_OK);
    T_EQ_UL(cat89_openopt_input_count(h), 1);
    T_EQ_UL(cat89_openopt_output_count(h), 1);
    T_EQ_UL(cat89_openopt_outputs(h)[0], 3);
    T_STATUS(cat89_polyrel_membership(h, &x, 1, &y, 1, NULL, &p), CAT89_OK);
    T_STATUS(cat89_opt_validate(p, witness, 4, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 0.0);
    witness[3] = 18.0;
    T_STATUS(cat89_opt_validate(p, witness, 4, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL,
        witness, 4, &result, &value), CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL);
#endif
    cat89_opt_release(p);
    p = NULL;
    y = 18.0;
    T_STATUS(cat89_polyrel_membership(h, &x, 1, &y, 1, NULL, &p), CAT89_OK);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL,
        witness, 4, &result, &value), CAT89_OK);
    T_ASSERT(result == CAT89_OPT_INFEASIBLE);
#endif
    cat89_opt_release(p);
    T_STATUS(cat89_openopt_identity(1, CAT89_OPT_MINIMIZE, NULL, &id), CAT89_OK);
    T_STATUS(cat89_openopt_tensor(f, id, NULL, &tensor), CAT89_OK);
    T_EQ_UL(cat89_openopt_input_count(tensor), 2);
    T_EQ_UL(cat89_openopt_output_count(tensor), 2);
    T_EQ_UL(cat89_openopt_inputs(tensor)[1], 2);
    T_EQ_UL(cat89_openopt_outputs(tensor)[1], 2);
    cat89_openopt_release(tensor);
    cat89_openopt_release(id);
    cat89_openopt_release(h);
    cat89_openopt_release(g);
    cat89_openopt_release(f);
}

static void test_empty_and_repeated_ports(void)
{
    cat89_openopt *id = NULL;
    cat89_openopt *empty = NULL;
    cat89_openopt *p = NULL;
    cat89_opt_problem *q = NULL;
    double x = 2.0;
    double y = 3.0;
    double value;
    int valid;
    T_STATUS(cat89_openopt_identity(0, CAT89_OPT_MINIMIZE, NULL, &empty), CAT89_OK);
    T_STATUS(cat89_openopt_identity(1, CAT89_OPT_MINIMIZE, NULL, &id), CAT89_OK);
    T_STATUS(cat89_openopt_compose(id, empty, NULL, &p), CAT89_DOMAIN);
    T_ASSERT(p == NULL);
    T_STATUS(cat89_openopt_tensor(empty, id, NULL, &p), CAT89_OK);
    T_STATUS(cat89_polyrel_membership(p, &x, 1, &y, 1, NULL, &q), CAT89_OK);
    T_STATUS(cat89_opt_validate(q, &x, 1, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
    cat89_opt_release(q);
    cat89_openopt_release(p);
    cat89_openopt_release(id);
    cat89_openopt_release(empty);
}

int main(void)
{
    T_START();
    test_affine_compose();
    test_empty_and_repeated_ports();
    return T_END() ? 0 : 1;
}
