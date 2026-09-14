#include "common_defs.h"

struct nexis_flags_t nexis_flags;

int number_of_required_nodes(enum elem_type_t elem_type)
{
	switch (elem_type)
	{
		case S4:
		case S4R:
			return 4;

		case S3:
			return 3;

		case BAR:
		case BEAM:
			return 2;

		default:
			return 0;
	}
}

