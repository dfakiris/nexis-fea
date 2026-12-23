#include "df_vector_math.h"
#include "common_defs.h" // struct node

#include <math.h>

struct df_math_vec
{
	double x;
	double y;
	double z;
};

struct df_math_vec* df_math_create_vector(const double x, const double y, const double z)
{
	struct df_math_vec *vector = malloc(sizeof(struct df_math_vec));

	if (!vector)
		return NULL;

	vector->x = x;
	vector->y = y;
	vector->z = z;

	return vector;
}

struct df_math_vec* direction_vector(const struct df_math_vec *pos_a, const struct df_math_vec *pos_b)
{
	// Check that pos_a and pos_b are valid positions.
	if (!pos_a || !pos_b)
		return NULL;


	struct df_math_vec *unit_vec = malloc(sizeof(struct df_math_vec));

	if (!unit_vec)
		return NULL;

	double dx = pos_b->x - pos_a->x;
	double dy = pos_b->y - pos_a->y;
	double dz = pos_b->z - pos_a->z;

	double L = sqrt(dx*dx + dy*dy + dz*dz);

	if (L <1e-12)
		return (struct df_math_vec){0.0,0.0,0.0};
	else
		return (struct df_math_vec){dx, dy, dz};
}

/* Dot product */
double df_math_dot_product(const struct df_math_vec *a, const struct df_math_vec *b)
{
	return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

/* Cross product */
struct df_math_vec* df_math_cross_product(const struct df_math_vec *a, const struct df_math_vec *b)
{
	if (!a || !b)
		return NULL;

	struct df_math_vec *c = NULL;

	c = malloc(sizeof(struct df_math_vec));

	if (!c)
		return NULL;

	c->x = a->y*b->z - a->z*b->y;
	c->y = a->z*b->x - a->x*b->z;
	c->z = a->x*b->y - a->y*b->x;

	return c;
}
