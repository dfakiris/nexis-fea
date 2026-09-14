#ifndef NEXIS_COMMON_DEFS_H
#define NEXIS_COMMON_DEFS_H

#ifndef NEXIS_COMPILED_VERSION
#define NEXIS_COMPILED_VERSION 0.1
#endif

#include "df-containers/df_vector.h"

#include <stddef.h>

/* Program flags. */
struct nexis_flags_t
{
	unsigned int flag_quiet : 1;
	unsigned int flag_checkonly : 1;
	unsigned int flag_hasjob : 1;

};

extern struct nexis_flags_t nexis_flags;

enum elem_type_t {NO_TYPE, S4, S4R, S3, BAR, BEAM};

/* Node object
 id			node id
 pos		position of node
 dof		Degrees of freedom on node: Ux, Uy, Uz, Rx, Ry, Rz
 load		nodal loads: Fx, Fy, Fz, Mx, My, Mz */
struct node
{
	unsigned int id;
	double pos[6];
	int dof[6];
	double load[6];
};

struct element
{
	unsigned int id;
	enum elem_type_t type;
	int *node_id;
};

struct node_set
{
	char *name;
	DF_CVECTOR *nodes;
};

struct element_set
{
	char *name;
	DF_CVECTOR *elems;
};

int number_of_required_nodes(enum elem_type_t elem_type);

#endif /* NEXIS_COMMON_DEFS_H */
