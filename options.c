#include "options.h"
#include "df_vector.h"

#ifndef NEXIS_COMPILED_VERSION
#define NEXIS_COMPILED_VERSION "0.0"
#endif

static const char usage_string[] =  "nexis	[-v | --version] [-h | --help] [-c <var>=<val>]\n"
									"       [-j <input file>] [--quiet] [--checkonly]\n";


int process_options(int argc, char *argv[])
{
	if (argc == 1)
	{
		printf("No inputs...\n");
		printf(usage_string);
		return 1;
	}
	else if (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))
	{
		printf(usage_string);
		return 0;
	}
	else if (!strcmp(argv[1], "-v") || !strcmp(argv[1], "--version")
	{
		printf(NEXIS_COMPILED_VERSION);
		printf("\n");
		return 0;
	}




	return 0;
}
