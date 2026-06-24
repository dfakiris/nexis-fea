#include "options.h"
#include "df_vector.h"

#include <stddef.h> // size_t
#include <string.h>	// strcmp
#include <stdio.h>	// printf
#include <unistd.h> // access()

#ifndef NEXIS_COMPILED_VERSION
#define NEXIS_COMPILED_VERSION "0.0"
#endif

static const char usage_string[] =  "nexis	[-v | --version] [-h | --help] [-c <var>=<val>]\n"
									"       [-j <input file>] [--quiet] [--checkonly]\n";

unsigned int flags = 0;

static const char ext[] = ".inpd";
/* Checks that the job filename extension is an input deck */

static int check_file_extension(char *filename)
{
	if (!filename)
		return 0;
	const size_t extlen = strlen(ext);


	size_t fnlen = strlen(filename);

	if (fnlen <= extlen)
		return 0;

	return !strcmp(filename + fnlen - extlen, ext);
}

void set_flag(unsigned int *bitfield, unsigned int flag)
{
	*bitfield |= flag;
}

void clear_flag(unsigned int *bitfield, unsigned int flag)
{
	*bitfield &= flag;
}

int check_flag(unsigned int *bitfield, unsigned int flag)
{
	return (*bitfield & flag) != 0;
}

/* processes options passed to the program
	Returns:
	0: run job
	1: help or version flag. Do not run the rest of the program
	2: no inputs. Do not run the rest of the program
	3: invalid input file
 */
int process_options(int argc, char *argv[])
{
	if (argc == 1)
	{
		printf("No inputs...\n");
		printf(usage_string);
		return 2;
	}

	int number_options = 0;

	char *j = NULL;

	for (int i = 0; i < argc; i++)
	{
		char *arg = argv[i];

		if (!strcmp(arg, "--"))
			break;

		if (!strcmp(arg, "-h") || !strcmp(arg, "--help"))
		{
			printf(usage_string);
			return 1;
		}

		if (!strcmp(arg, "-v") || !strcmp(arg, "--version"))
		{
			printf(NEXIS_COMPILED_VERSION);
			printf("\n");
			return 1;
		}

		if (!strcmp(arg, "-j") && strlen(argv[i+1]) > strlen(ext))
		{
			if (check_file_extension(argv[i+1]) && j == NULL)
			{
				j = argv[i+1];
				i++;
			}
		}

		if (!strcmp(arg, "--checkonly") && !check_flag(&flags, FLAG_CHECKONLY))
		{
			set_flag(&flags, FLAG_CHECKONLY);
		}

		if (!strcmp(arg, "--quiet") && !check_flag(&flags, FLAG_QUIET))
		{
			set_flag(&flags, FLAG_QUIET);
		}

		if (arg[0] == '-' && strlen(arg) == 2)
			number_options++;
	}


	if (!j)
	{
		printf("ERROR: No job file defined...\n%s\n", usage_string);
		return 3;
	}
	else if (access(j, F_OK)!=0)
	{
		printf("ERROR: Job file specified does not exist...\n");
		return 3;
	}

	// printf("Job: %s \nQuiet: %d \nCheck Only: %d\n", j, check_flag(&flags, FLAG_QUIET), check_flag(&flags, FLAG_CHECKONLY));

	return 0;
}
