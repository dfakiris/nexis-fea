#include "options.h"

#include <stdio.h>

#ifndef NEXIS_COMPILED_VERSION
#define NEXIS_COMPILED_VERSION "0.0"
#endif


static const char usage_string[] =  "nexis	[-v | --version] [-h | --help] [-c <var>=<val>]\n"
									"       [-j <input file>] [--quiet] [--checkonly]\n";


static const char ext[] = ".inp";

/* Applies the file extension to a string.
 * Returns:
 *  0: Could not apply
 *  1: Applied correctly */
static int apply_file_extension(char **filename)
{
	if (!filename || !*filename)
		return 0;

	char *ptr = malloc(strlen(*filename) + strlen(ext) + 1);

	if (!ptr)
		return 0;

	// ptr has been allocated
	strcpy(ptr, *filename);
	strcat(ptr, ext);

	free(*filename);

	*filename = ptr;

	ptr = NULL;

	return 1;
}

/* Checks to see if the filename has the .inp extention.
 * Returns:
 * 0: Does not have the extension.
 * 1: Has the extension */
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

/* Checks to see if the input file spcefied exists.
 * Returns:
 * -1: Error
 *  0: File does not exist
 *  1: File exists */
static int check_jobfile(const char* filename)
{
	if (!filename)
	{
		printf("ERROR: Filename is NULL\n");
		return -1;
	}


	// Find the last instance of '.'
	const char *ptr = strrchr( (filename), '.' );
	char *full_name = NULL;
	int allocated = 0;

	if (ptr && (strcmp(ptr, ext) == 0))
	{
		/* Filename contains the .inp extension, therefore no need to add it. */
		full_name = filename;
	}
	else
	{
		// add .inp at end of file
		full_name = malloc(strlen(filename) + strlen(ext) + 1);
		if (!full_name)
			return -1;

		allocated = 1;

		strcpy(full_name, filename);

		strcat(full_name, ext);
	}

	int exists = (access(full_name, F_OK) == 0);

	if (allocated)
		free(full_name);

	return exists;
}

/* processes options passed to the program
	Returns:
	-1: other error;
	 0: run job
	 1: help or version flag. Do not run the rest of the program
	 2: no inputs. Do not run the rest of the program
	 3: invalid input file
 */
int process_options(int argc, char *argv[], char **jobfile)
{

	if (argc == 1)
	{
		printf("No inputs...\n");
		printf(usage_string);
		return 2;
	}


	for (int i = 1; i < argc; i++)
	{
		char *arg = argv[i];

		// if (!strcmp(arg, "--"))
		// 	break;

		if (!strcmp(arg, "-h") || !strcmp(arg, "--help"))
		{
			printf(usage_string);
			return 1;
		}

		if (!strcmp(arg, "-v") || !strcmp(arg, "--version"))
		{
			printf("Nexis vection %f\n", NEXIS_COMPILED_VERSION);
			return 1;
		}

		if (!strcmp(arg, "-j"))
		{
			if ((i + 1 >= argc) || (argv[i + 1][0] == '-'))
			{
				printf("ERROR: No input file specified...\n");
				return 3;
			}

			if (*jobfile)
			{
				printf("ERROR: Only one input file is allowed.\n");
				return 3;
			}

			if (check_jobfile(argv[i + 1]) == 0)
			{
				printf("Input file '%s' does not exist.\n", argv[i + 1]);
				return 3;
			}

			*jobfile = malloc(strlen(argv[i + 1]) + 1);



			if (!*jobfile)
				return -1;

			strcpy(*jobfile, argv[i + 1]);



			if (!check_file_extension(*jobfile))
				if (!apply_file_extension(jobfile))
					return -1;
			i++;
		}

		if (!strcmp(arg, "--checkonly") && !nexis_flags.flag_checkonly)
		{
			nexis_flags.flag_checkonly = 1;
		}

		if (!strcmp(arg, "--quiet") && !nexis_flags.flag_quiet)
		{
			nexis_flags.flag_quiet = 1;;
		}

	}

	return 0;
}
