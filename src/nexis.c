#include "common_defs.h"
#include "options.h"
#include "df-containers/df_vector.h"
#include "input_parser.h"
#include "nexis_logging.h"

#include <stdlib.h>

#define NEXIS_INITIAL_VECTOR_CAPACITY 1000


#define NEXIS_TITLE_BLOCK \
"\n\n"\
"                                        NEXIS FEA\n"\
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

	struct model_t model;

	model.nodes = df_create_vector(sizeof(struct node), NEXIS_INITIAL_VECTOR_CAPACITY, NULL, NULL, NULL, NULL);
	model.elements = df_create_vector(sizeof(struct element), NEXIS_INITIAL_VECTOR_CAPACITY, NULL, NULL, NULL, NULL);
	model.nsets = df_create_vector(sizeof(struct set_t), NEXIS_INITIAL_VECTOR_CAPACITY, construct_nset, copy_set, move_set, destroy_set);
	model.elsets = df_create_vector(sizeof(struct set_t), NEXIS_INITIAL_VECTOR_CAPACITY, construct_elset, copy_set, move_set, destroy_set);
	model.materials = df_create_vector(sizeof(struct material), NEXIS_INITIAL_VECTOR_CAPACITY, NULL, NULL, NULL, NULL);


	if ( !model.nodes || !model.elements || !model.nsets || !model.elsets || !model.materials)
	{
		printf("Could not allocate storage. Exiting.. \n");
		return -1;
	}

	errorcode = open_log_file(jobfile);


	if (errorcode)
	{
		printf("Could not open log file. Exiting... \n");

		df_delete_vector(&model.nodes);
		df_delete_vector(&model.elements);
		df_delete_vector(&model.nsets);
		df_delete_vector(&model.elsets);
		df_delete_vector(&model.materials);

		return errorcode;
	}

	if (nexis_flags.flag_quiet == 0)
		printf("Nexis version %f\nInput deck:%s\n", NEXIS_COMPILED_VERSION, jobfile);

	// Print title block on the log file.
	nexis_log(NEXIS_TITLE_BLOCK, jobfile, NEXIS_COMPILED_VERSION);


	// 0: good. 1: not good.
	errorcode = parse_input_file(jobfile, &model);


	printf(	"parsed %zu nodes, %zu elements, %zu nsets, %zu elsets\n",
			df_vector_size(model.nodes),
			df_vector_size(model.elements),
			df_vector_size(model.nsets),
			df_vector_size(model.elsets));


	printf("ELSETS:\n");

	for (size_t i = 0; i < df_vector_size(model.elsets); i++)
	{
		struct set_t *set = (struct set_t*)df_vector_at(model.elsets, i);
		printf("NAME: %s ELEMENTS: %zu\n", set->name, df_vector_size(set->ids));
	}

	printf("main(): errorcode: %d\n", errorcode);


	if (errorcode)
	{
		close_log_file();

		df_delete_vector(&model.nodes);
		df_delete_vector(&model.elements);
		df_delete_vector(&model.nsets);
		df_delete_vector(&model.elsets);
		df_delete_vector(&model.materials);

		return errorcode;
	}


	close_log_file();

	df_delete_vector(&model.nodes);
	df_delete_vector(&model.elements);
	df_delete_vector(&model.nsets);
	df_delete_vector(&model.elsets);
	df_delete_vector(&model.materials);

	return 0;
}
