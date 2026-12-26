#ifndef NEXIS_COMMON_DEFS_H
#define NEXIS_COMMON_DEFS_H

#ifndef NEXIS_COMPILED_VERSION
#define NEXIS_COMPILED_VERSION 0.1
#endif

// Constant to set the number of characters allowed to form the
// name of a nset or elset. 80 characters in the name, plus '\0'.
#define NEXIS_NAME_LENGTH 81

#include "df-containers/df_vector.h"

#include <stddef.h>
#include <stdio.h>


// Variable to encode element types.
enum elem_type_t {
	S8,			//
	S8R,		//
	S6,			//
	S4,			//
	S4R,		//
	S3,			//
	B21,		//
	B22,		//
	B23,		//
	B31,		//
	B32,		//
	B33,		//
	T2D2,		//
	T2D3,		//
	T3D2,		//
	T3D3,		//
};

enum load_type_t {
	CLOAD,
	DLOAD,

};

/* Program flags. */
struct nexis_flags_t
{
	unsigned int flag_quiet : 1;
	unsigned int flag_checkonly : 1;
	unsigned int flag_hasjob : 1;

};

extern struct nexis_flags_t nexis_flags;

/* Defines whether a set is ELSET or NSET.
 * NO_TYPE is used to indicate constructor failure */
enum set_type_t {TYPE_NSET, TYPE_ELSET, NO_TYPE};

/* Section type enumeration */
enum section_type_t {
	SOLID_SECTION,
	SHELL_SECTION,
	BEAM_SECTION,
	BEAM_GENERAL_SECTION,
	MEMBRANE_SECTION
};

/* Node object
 id			node id.
 pos		position of node
 dof		Degrees of freedom on node: Ux, Uy, Uz, Rx, Ry, Rz
 load		nodal loads: Fx, Fy, Fz, Mx, My, Mz */
struct node
{
	unsigned int id;
	double pos[6];
};

struct element
{
	unsigned int id;
	enum elem_type_t type;
	unsigned int *node_id;
	char mat_name[NEXIS_NAME_LENGTH];
	char setion_name[NEXIS_NAME_LENGTH];
};

struct set_t
{
	char name[NEXIS_NAME_LENGTH];
	enum set_type_t set_type;
	DF_CVECTOR *ids;
};

struct material
{
	char name[NEXIS_NAME_LENGTH];

	double E_mod;	// Elastic Modulus
	double G_mod;	// Shear Modulus
	double rho;		// Density
	double v;		// Poisson's Ratio'
};

/* Section object. Necessary details have been defined.
	Each section will need it's own entries. Need to figure out how to
	do that. */
struct section_t
{
	enum section_type_t section_type;
	char section_name[NEXIS_NAME_LENGTH];
	char assigned_to[NEXIS_NAME_LENGTH];
	double section_area;
};

struct load_t
{
	double magnitude;

	DF_CVECTOR *elems;
	DF_CVECTOR *nodes;
	DF_CVECTOR *elsets;
	DF_CVECTOR *nsets;
};

struct load_step_t
{
	char step_name[NEXIS_NAME_LENGTH];

	DF_CVECTOR *loads;
};

struct model_t
{
	DF_CVECTOR *nodes;
	DF_CVECTOR *elements;
	DF_CVECTOR *nsets;
	DF_CVECTOR *elsets;
	DF_CVECTOR *materials;
	DF_CVECTOR *sections;
};

/* Will return the number of required nodes for each type of element
 * Returns 0 if an unknown type is passed. */
int number_of_required_nodes(enum elem_type_t elem_type);

// Does not allocate space. Only sets up the allocated space.
void construct_nset(void *set, void *param);

// Does not allicate space. Only sets up the allocated space.
void construct_elset(void *set, void *param);

// Deep-copy an set from one object to the other.
void copy_set(void *dest, const void *src);

// Move set to new object.
void move_set(void *dest, void *src);

// Destroy set.
void destroy_set(void *set);


#endif /* NEXIS_COMMON_DEFS_H */
