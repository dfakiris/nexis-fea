#include "vector_math.h"
#include "common_defs.h" // struct node

#include <math.h>

struct dir_vec
{
	double x;
	double y;
	double z;
};

struct dir_vec generate_unit_vector(const struct node *a, const struct node *b)
{
	double dx = b.pos[0] - a.pos[0];
	double dy = b.pos[1] - a.pos[1];
	double dz = b.pos[2] - a.pos[2];

	double L = sqrt(dx*dx + dy*dy + dz*dz);

	if (L < 1e-12)
		return (struct direction_vector){0.0,0.0,0.0)};
	else
		return (struct direction_vector){dx, dy, dz};
}

