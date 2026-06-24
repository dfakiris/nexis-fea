#ifndef NEXIS_COMPILED_VERSION
#define NEXIS_COMPILED_VERSION "0.1"
#endif

#include "options.h"
#include "common_defs.h"



int main(int argc, char *argv[])
{
	int errorcode = process_options(argc, argv);

	if (!errorcode)
	{
		// No errors - run job
	}

	struct mesh *mesh;



	return errorcode;
}
