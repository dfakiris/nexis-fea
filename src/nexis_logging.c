#include "nexis_logging.h"

static char log_ext[] = ".log";

static FILE *logfile;


/* Checks to see if the input file spcefied exists.
 * Returns:
 * -1: Error
 *  0: File does not exist
 *  1: File exists */
static int check_logfile(const char* filename)
{
	if (!filename)
	{
		printf("ERROR: Filename is NULL\n");
		return -1;
	}

	int exists = (access(filename, F_OK) == 0);

	return exists;
}


int open_log_file(const char *filename)
{

	const char *period = strrchr(filename, '.');

	if (!period)
		return 1;

	size_t length = (size_t)(period - filename);

	if (length == 0)
		return 1;

	/* + 4 for ".log", + 1 for '\0' */
	char *logfile_name = malloc(length + 5);



	if (!logfile_name)
		return 1;

	memcpy(logfile_name, filename, length);
	memcpy(logfile_name + length, ".log", 5);

	//printf("In open_log_file() - logfile_name: %s\n", logfile_name);

	if (access(logfile_name, F_OK) == 0){
		char ow = '1';

		do {
			printf("Log file \'%s\' already exists. Overwrite? (Y/N): ", logfile_name);
			scanf(" %c", &ow);
		} while (ow != 'Y' && ow != 'y' && ow != 'N' && ow != 'n');


		if (ow == 'N' || ow == 'n')
		{
			return 2;
		}
	}


	logfile = fopen(logfile_name, "w");

	free(logfile_name);

	if (!logfile)
		return 2;

	return 0;
}

int nexis_log(const char *fmt, ...)
{
	if (!logfile)
		return 1;

	va_list args;
	va_start(args, fmt);

	vfprintf(logfile, fmt, args);

	va_end(args);

	fflush(logfile);
	return 0;
}

int nexis_log_error(const char *fmt, ...)
{
	if (!logfile)
		return 1;

	va_list args;
	va_start(args, fmt);

	// vprintf(logfile, "***ERROR: ")
	vfprintf(logfile, fmt, args);

	va_end(args);

	fflush(logfile);
	return 0;
}

int nexis_log_note(const char *fmt, ...)
{
	if (!logfile)
		return 1;

	va_list args;
	va_start(args, fmt);

	vfprintf(logfile, fmt, args);

	va_end(args);

	fflush(logfile);
	return 0;
}

void close_log_file()
{
	if (logfile)
	{
		fclose(logfile);
		logfile = NULL;
	}
}
