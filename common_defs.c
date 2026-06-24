#include "common_defs.h"

enum elem_type { QUAD4, QUAD4R, TRI3, TRUSS};

/* Node object
	id			node id
	position	position of node
	dof			Degrees of freedom on node: Ux, Uy, Uz, Rx, Ry, Rz
	load		nodal loads: Fx, Fy, Fz, Mx, My, Mz */

struct node
{
	unsigned int id;

	double position[6];

	int dof[6];

	double load[6];
};

struct element
{
	unsigned int id;

	enum elem_type type;

	struct node *nodes;
};

struct mesh
{
	size_t num_nodes;
	size_t num_elems;

	struct node* 		nodes;
	struct element* 	elems;
};

int number_of_required_nodes(enum elem_type typ)
{
	switch (typ)
	{
		case QUAD4:
		case QUAD4R:
			return 4;

		case TRI3:
			return 3;

		case TRUSS:
			return 2;
		default:
			return 0;
	}
}

