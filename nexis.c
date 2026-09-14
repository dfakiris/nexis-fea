#include "common_defs.h"
#include "options.h"
#include "df-containers/df_vector.h"
#include "input_parser.h"
#include "nexis_logging.h"

#include <stdlib.h>


#define NEXIS_TITLE_BLOCK \
"\n\n"\
"                                          NEXIS\n"\
"\n"\
"                              FINITE ELEMENT ANALYSIS SOLVER\n"\
"\n"\
"                              INPUT FILE: %s\n"\
"\n"\
"                              NEXIS VERSION %0.1f\n"

int main(int argc, char *argv[])
{
	char *jobfile = NULL;

	nexis_flags.flag_quiet = 0;
	nexis_flags.flag_checkonly = 0;
	int errorcode = process_options(argc, argv, &jobfile);

	if (errorcode)
		return errorcode;



	DF_CVECTOR *nodes = df_create_vector(sizeof(struct node), 1000, NULL, NULL, NULL, NULL);
	DF_CVECTOR *elements = df_create_vector(sizeof(struct element), 1000, NULL, NULL, NULL, NULL);

	DF_CVECTOR *nsets = df_create_vector(sizeof(struct node_set), 1000, NULL, NULL, NULL, NULL);
	DF_CVECTOR *elsets = df_create_vector(sizeof(struct element_set), 1000, NULL, NULL, NULL, NULL);




	if (!nodes || !elements || !nsets || !elsets)
	{
		printf("Could not allocate storage. Exiting.. \n");
		return -1;
	}

	errorcode = open_log_file(jobfile);

	if (errorcode)
	{
		printf("Could not open log file. Exiting... \n");
		return errorcode;
	}

	if (nexis_flags.flag_quiet == 0)
		printf("Nexis version %f\nInput deck:%s\n", NEXIS_COMPILED_VERSION, jobfile);

	// Print title block on the log file.
	nexis_log(NEXIS_TITLE_BLOCK, jobfile, NEXIS_COMPILED_VERSION);


	errorcode = parse_input_file(jobfile, nodes, elements, nsets, elsets);

	if (errorcode)
	{
		close_log_file();
		return errorcode;
	}


	close_log_file();

	return 0;
}
