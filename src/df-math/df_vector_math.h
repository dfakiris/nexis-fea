#ifndef NEXIS_VECTOR_MATH_H
#define NEXIS_VECTOR_MATH_H

/* This library implements a number of usefull vector functions. */

// Vector object.
struct df_math_vec;

struct df_math_vec* df_math_create_vector(const double x, const double y, const double z);

// Generates a unit verctor pointing from A to B.
struct df_math_vec* direction_vector(const struct df_math_vec *pos_a, const struct df_math_vec *pos_b);

// Vector dot product.
double df_math_dot_product(const struct df_math_vec *a, const struct df_math_vec *b);

// Vector cross product. Returns C = A x B
struct df_math_vec* df_math_cross_product(const struct df_math_vec *a, const struct df_math_vec *b);

#endif
