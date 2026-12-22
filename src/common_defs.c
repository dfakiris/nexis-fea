#include "common_defs.h"

/* Global flags variable. */
struct nexis_flags_t nexis_flags;

int number_of_required_nodes(enum elem_type_t elem_type)
{
	switch (elem_type)
	{
		case S8:		// 8-node full integration quad element
		case S8R:		// 8-node reduced integration quad
			return 8;

		case S6:		// 6-node tri element
			return 6;

		case S4:		// Fully integrated quad element
		case S4R:		// Partially integrated quad element
			return 4;

		case S3:		// Tri element
		case B22:		// 2 dimensional 3-node quadratic beam element
		case B32:		// 3 dimensional 3-node quadratic beam element
		case T2D3:		// 2 dimensional 3-node quadratic truss element
		case T3D3:		// 3 dimensional 3-node quadratic truss element
			return 3;

		case T2D2:		// 2 dimensional 2-node truss element
		case T3D2:		// 3 dimensional 2-node truss element
		case B21:		// 2 dimensional 2-node linear beam element
		case B31:		// 3 dimensional 2-node linear beam element
		case B23:		// 2 dimensional 2-node cubic beam element
		case B33:		// 3 dimensional 2-node cubic beam element
			return 2;

		default:
			return 0;
	}
}

void construct_nset(void *set, void *param)
{
	if (!set)
		return;

	// Dereferenced pointers.
	struct set_t *set_ptr = (struct set_t*)set;


	// Initialise id vector.
	set_ptr->ids = df_create_vector(sizeof(unsigned int), 10, NULL, NULL, NULL, NULL);

	// Set type is the error checking for vector allocation.
	if (set_ptr->ids)
		set_ptr->set_type = TYPE_NSET;
	else
		set_ptr->set_type = NO_TYPE;

}

void construct_elset(void *set, void *param)
{
	if (!set)
		return;

	// Dereferenced pointers.
	struct set_t *set_ptr = (struct set_t*)set;


	// Initialise id vector.
	set_ptr->ids = df_create_vector(sizeof(unsigned int), 10, NULL, NULL, NULL, NULL);

	// Set type the error checking for vector allocation.
	if (set_ptr->ids)
		set_ptr->set_type = TYPE_ELSET;
	else
		set_ptr->set_type = NO_TYPE;

}

// Copies a set across. Does not allocate / deallocate.
void copy_set(void *dest, const void *src)
{
	if (!dest || !src)
		return;

	const struct set_t *sp = (const struct set_t*)src;
	struct set_t *dp = (struct set_t*)dest;

	strcpy(dp->name, sp->name);

	dp->ids = df_create_vector(sizeof(unsigned int),
							   df_vector_capacity(sp->ids),
							   NULL, NULL, NULL, NULL);

	if (dp->ids)
	{
		dp->set_type = sp->set_type;


		if (df_vector_size(sp->ids) > 0)
		{
			// copy the id vector across.
			for (size_t i = 0; i < df_vector_size(src); i++)
				df_vector_push_back(dp->ids, df_vector_at(sp->ids, i));
		}
	}
	else
		dp->set_type = NO_TYPE;

}

// Move the set across. Does not allocate / deallocate.
void move_set(void *dest, void *src)
{
	if (!dest || !src)
		return;

	struct set_t *dp = (struct set_t*)dest;
	struct set_t *sp = (struct set_t*)src;

	dp->ids = sp->ids;
	strcpy(dp->name, sp->name);
	dp->set_type = sp->set_type;

	sp->ids = NULL;
	sp->set_type = NO_TYPE;
}

// Destructor. Does not deallocate.
void destroy_set(void *set)
{
	if (!set)
		return;

	struct set_t *ptr = (struct set_t*)set;

	df_delete_vector(&ptr->ids);

	ptr->set_type = NO_TYPE;

}
