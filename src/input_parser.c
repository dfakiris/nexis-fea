#include "input_parser.h"

// maximum buffer size.
static const int buff_max = 1024;

size_t file_line;

// Handle to input deck being processed.
static FILE *inputfile;

struct block
{
	const char *title;
	int (*parser_fun)(char *line, struct model_t *model);
};

// Searches element by id and returns a pointer. If no element found,
// it returns NULL.
static struct element* get_element_by_id(DF_CVECTOR *elems, const int elem_id)
{
	if (!elems)
		return NULL;

	struct element *p;

	for (size_t i = 0; i < df_vector_size(elems); i++)
	{
		p = (struct element*)df_vector_at(elems, i);

		if (p->id == elem_id)
			return p;
	}

	return NULL; // Element not found
}


// Comparator function used in qsort
static int compare_ints(const void *a, const void *b)
{
	int i = *(const int *)a;
	int j = *(const int *)b;

	return (i > j) - (i < j);
}

// Set sorter function.
static void sort_set(struct set_t *in_set)
{
	if (!in_set->ids)
		return;


	size_t set_size = df_vector_size(in_set->ids);

	if (set_size < 2)
		return;

	// Sort vector
	qsort((int*)df_vector_data(in_set->ids), set_size, sizeof(int), compare_ints);

	// Remove duplicates

	size_t i = 1;

	while (i < df_vector_size(in_set->ids))
	{

		int *c = (int *)df_vector_at(in_set->ids, i);
		int *p = (int *)df_vector_at(in_set->ids, i - 1);

		if (*c == *p)
			df_vector_erase(in_set->ids,i);
		else
			i++;

	}

}


/* Checks how many fields a dataline has.
 *
 * NOTE: str MUST be null terminated
 *
 * Example:
 * 1001, 1.00, 3.00, 0.00 -> 4 fields
 *
 * Return values:
 * -1	:	Input string is NULL.
 * >=0	:	Number of fields */
static int number_of_fields_in_dataline(const char *str, const char delim)
{
	if (!str)
		return -1;

	// nf	:	The number of fields identified
	// j	:	index in the string where the delimiter was last identified
	// i	:	really?

	int nf = 0;
	int j = -2;	// initialise to -10 because 0 would imply

	size_t i = 0;

	if (str[0] == '\0')
		return 0;

	if ((str[1] != '\n') && (str[i] != ','))
		nf++;

	while (str[i] != '\0')
	{
		if (str[i] == delim)
			j = i;

		if ((j == i - 1) && (str[i] != '\0') && (str[i] != '\n'))
			nf++;


		i++;
	}



	return nf;
}

/* Strips white space from string. Inclusive of ' ', '\t' and '\n'.
 * String must be null terminated for this function to work.  */
static void strip_string(char *str)
{
	if (str)
	{
		int i = 0, j = 0;

		while (str[i] != '\0')
		{
			if (str[i] != ' ' && str[i] != '\t' && str[i] != '\n')
			{
				str[j] = str[i];
				j++;
			}
			i++;
		}
		str[j] = '\0';
	}
}

// Returns the number of characters read, -1 on EOF/error, or -2 on truncation
static int nexis_getline(FILE *fp, char *line, int max)
{

	if (max <= 0 || line == NULL || fp == NULL)
		return -1;

	if (fgets(line, max, fp) == NULL)
		return -1;

	file_line++;

	// Safely get length without re-scanning the whole string
	int len = 0;
	while (line[len] != '\0')
	{
		len++;
	}

	// Check if the line was truncated (no newline at the end, and buffer is full)
	if (len == max - 1 && line[len - 1] != '\n')
	{
		// Optional: clear the rest of the line from the stream here if desired
		return -2; // Special code indicating truncation occurred
	}

	return len;
}

/* Parses *ELEMENT section.
 * Return:
 * 0	: All ok.
 * 1	: New section found.
 * 2	: EOF.
 * -1	: parsing error.
 line does not need to be rescanned after parsing.*/
static int parse_heading(char *line, struct model_t *model)
{
	// Function starts with line containing *heading

	nexis_getline(inputfile, line, buff_max);

	nexis_log("\n------------\nHeading: \n");

	while (1){
		if (line[0] == '*' && line[1] != '*')
		{
			nexis_log("\nEnd Heading Block\n------------\n");
			return 3;
		}

		if (line[0] != '*' && line[0] != '\n' )
			nexis_log("%s", line);

		nexis_getline(inputfile, line, buff_max);

	}



	return 0;
}

/* Parses *NODE section.
 * Return:
 * 0  : All ok - line is left as is, and does not need to be rescanned.
 * 1  : Error
 * 2  : EOF
 * 3  : New Block Found error. */
static int parse_nodes(char *line, struct model_t *model)
{
	if (!model->nodes || !model->nsets)
		return 1;

	// parse node options

	/* The function starts with line in the following state: *NODE,NSET=ALL_NODES
		Prior to calling this function, it has been confirmed that the line begins
		with *NODE using strncmp(). strtok is uninitialised. */


	char *token = strtok(line,","); // Get the start of the line

	/* Check if there are options */
	token = strtok(NULL, ",");

	// If present, this is set to the NSET specified in the *NODE block.
	// Parsed IDs are added to this set.
	struct set_t *nodeset = NULL;

	if (token) // there is an option
	{
		do
		{
			if (strncmp(token,"NSET=",5) == 0)
			{
				char *ptr = token + 5; // Move to the spot after '='.
				char *pstart = token + 5;

				while (*ptr != ',' && *ptr != '\0' && *ptr != '\n')
					ptr++;

				//nexis_log("Found nset with name: %.*s\n", (int)(ptr - pstart), pstart); // Check that this runs

				size_t nset_name_length = (size_t)(ptr - pstart);


				// Max 80 characters for a set name
				if (nset_name_length > 80)
				{
					nexis_log("Error at line %zu. NSET and ELSET names cannot be longer 80 characters", file_line);
					return 1;
				}

				char nset_name[81];

				strncpy(nset_name, pstart, nset_name_length);
				nset_name[nset_name_length] = '\0';


				const size_t num_nsets = df_vector_size(model->nsets);

				if (num_nsets == 0)
				{
					if (!df_vector_emplace_back(model->nsets, NULL)) 
					{
						printf("nset storage allocation problem. Exiting...");
						return 1;
					}

					nodeset = (struct set_t*)df_vector_back(model->nsets);

					if (nodeset->set_type == NO_TYPE)
					{
						printf("Could not construct NSET properly. Exiting...\n");
						return  1;
					}

					/* Copy name into vector */
					strncpy(nodeset->name, pstart, nset_name_length);
					nodeset->name[nset_name_length] = '\0';
				}
				else
				{
					for (size_t i = 0; i < num_nsets; i++)
					{
						nodeset = (struct set_t*)df_vector_at(model->nsets, i);
						if (!strcmp(  nodeset->name, nset_name ))
							break;

						if (i == num_nsets-1)
						{
							if (!df_vector_emplace_back(model->nsets,NULL))
							{
								printf("nset storage allocation problem. Exiting...\n");
								return 1;
							}

							nodeset = (struct set_t*)df_vector_back(model->nsets);
							break;
						}
					}
				}
			}
			else if (strncmp(token,"SYSTEM=",7) == 0)
			{
				nexis_log("Error at line %zu: Systems are not supported yet.\n", file_line);
				return 1;
			}
			else
			{
				nexis_log("ERROR at line %zu: Unsupported option found\n", file_line);
				return 1;
			}
			token = strtok(NULL, ",");
		} while (token);
	}

	int error = nexis_getline(inputfile, line, buff_max); // erorcode from nexis_getline.

	while (error > 0)
	{
		// Remove white space
		strip_string(line);

		// Check for comment or new section.
		if ((line[0] == '*' && line[1] == '*') || strlen(line)==0)
		{
			// Comment. Get a new line and get to the top of the loop.
			error = nexis_getline(inputfile,line,buff_max);
			continue;
		}
		else if (line[0] == '*' && line[1] != '*')
			return 3; // New section that isn't this *NODE section

		// Get the last node of the vector
		//struct node *nptr = (struct node*)df_vector_back(model->nodes);
		struct node new_node = {0};

		char *endptr;	// points to the first character we don't read

		unsigned long id = strtoul(line, &endptr, 10); // 10 -> base ten

		// Protect against bad ids
		if (endptr == line || *endptr != ',' || id == 0 || id > 999999999) 
		{
			nexis_log("Error at line %zu: Invalid node ID.\n", file_line);
			return 1;
		}

		new_node.id = id;
		char *startptr = endptr + 1;

		// x position of node.
		new_node.pos[0] = strtod(startptr, &endptr);

		if (startptr == endptr || *endptr != ',')
		{
			printf("Node id: %lu\nNode x-coordinate issue. Exiting...\n", id);
			return 1;
		}

		// y position of node
		startptr = endptr + 1;
		new_node.pos[1] = strtod(startptr, &endptr);

		if (startptr == endptr || *endptr != ',')
		{
			printf("Node id: %lu\nNode y-coordinate issue. Exiting...\n", id);
			return 1;
		}

		// z position of node
		startptr = endptr + 1;
		new_node.pos[2] = strtod(startptr, &endptr);

		if (startptr == endptr || *endptr != '\0')
		{
			printf("Node id: %lu\nNode z-coordinate issue. Exiting...\n", id);
			return 1;
		}

		// n: number of nodes in node vector.
		const size_t n = df_vector_size(model->nodes);
		unsigned int new_node_id = new_node.id;

		// Check for duplicate nodes
		if (n > 0)
		{
			struct node *nd;
			for (size_t i = 0; i < n; i++) // Band aid fix to ensure i've understood the problem
			{
				nd = df_vector_at(model->nodes,i);
				if (nd->id == id)
				{
					nexis_log("Error at line %zu while parsing node %u. Node id already exists. Terminating.\n", file_line, new_node_id);
					if (nexis_flags.flag_quiet == 0)
						printf("Error at line %zu while parsing node %u. Node id already exists. Terminating.\n", file_line, new_node_id);
					return 1;
				}
			}
		}

		if (!df_vector_push_back(model->nodes, &new_node))
		{
			nexis_log("Error: Couldn't add node to vector\n");
			return 1;
		}

		// Add node to node set
		if (nodeset)
		{
			if (!df_vector_push_back(nodeset->ids, &new_node_id))
				return 1;
		}

		// debug line to log all read nodes
		// nexis_log("%d, %0.2lf, %0.2lf, %0.2lf\n", nptr->id, nptr->pos[0], nptr->pos[1], nptr->pos[2] );

		// Deallocate new node.

		// Get a new line.
		error = nexis_getline(inputfile, line, buff_max);
	}

	if (error == -1)
	{
		nexis_log("ERROR: Reached End of File while in *NODE section.");
		return 2;
	}
	else if (error <= 0)
	{
		nexis_log ("ERROR: Input file error while in *NODE section");
		return 1;
	}

	return 0;
}

/* Parses *ELEMENT section.
 * Return:
 * 0  : All ok - line is left as is, and does not need to be rescanned.
 * 1  : New section found
 * 2  : EOF
 * -1 : parsing error. */
static int parse_elements(char *line, struct model_t *model)
{
	if (!model->elements || !model->elsets)
		return 1;


	//struct element_set *new_elset = NULL;
	enum elem_type_t eltype = NO_TYPE;

	char *token = strtok(line,","); // check if options exist. First time strtok returns the start of the line.

	struct set_t *elem_set = NULL;


	//token = strtok(NULL,","); // Options exist if token != NULL.

	token = strtok(NULL,",");

	int num_nodes;

	if (token)
	{
		do
		{
			if (strncmp(token,"ELSET=",6) == 0)
			{

				char *ptr = token + 6;
				char *pstart = token + 6;

				while (*ptr != ',' && *ptr != '\0' && *ptr != '\n')
					ptr++;

				size_t elset_name_length = (size_t)(ptr - pstart);

				// Max 80 characters for a set name
				if (elset_name_length > 80)
				{
					nexis_log("Error at line %zu, NSET and ELSET names cannot be longer than 80 characters", file_line);
					return 1;
				}

				char elset_name[81];

				strncpy(elset_name, pstart, elset_name_length);
				elset_name[elset_name_length] = '\0';

				const size_t num_elsets = df_vector_size(model->elsets);

				if (num_elsets == 0)
				{
					if (!df_vector_emplace_back(model->elsets, NULL))
						return 1;

					elem_set = (struct set_t*)df_vector_back(model->elsets);

					if (elem_set->set_type == NO_TYPE)
						return 1;

					strncpy(elem_set->name, pstart, elset_name_length);
					elem_set->name[elset_name_length] = '\0';

				}
				else
				{
					for (size_t i = 0; i < num_elsets; i++)
					{
						elem_set = (struct set_t*)df_vector_at(model->elsets, i);
						if (!strcmp(elem_set->name, elset_name))
							break;

						if (i == num_elsets - 1)
						{
							if (!df_vector_emplace_back(model->elsets, NULL))
								return 1;

							elem_set = (struct set_t*)df_vector_back(model->elsets);
							break;
						}
					}
				}


			}
			else if (strncmp(token,"Type=",5) == 0)
			{
				if (strncmp(token, "Type=T3D2",9) == 0)
				{
					// Section has T3D2 elements
					eltype = T3D2;
				}
				else
				{
					nexis_log("ERROR: Only T3D2 elements currently supported. Exiting.\n");
					return 1;
				}
			}
			token = strtok(NULL,",");
		} while (token);
	}

	if (eltype == NO_TYPE)
	{
		// "TYPE" tag has not been defined.
		nexis_log("ERROR at line %zu: *ELEMENT line does not specify an element type\n"\
				  "\tExtected format *ELEMENT, Type=[TYPE] [, ELSET=[NAME]]", file_line);
		return 1;
	}

	token = NULL;

	num_nodes = number_of_required_nodes(eltype);

	// proceed to parse elements.
	int error = nexis_getline(inputfile, line, buff_max); // erorcode from nexis_getline.

	struct element *new_elem = NULL;
	int *new_node_ids = NULL;

	size_t i; // General helper variable to not allocte on each loop.

	while (error > 0)
	{
		// remove white space
		strip_string(line);

		// Check for comment or new section.
		if ((line[0] == '*' && line[1] == '*') || strlen(line)==0)
		{
			// Comment. Get a new line and get to the top of the loop.
			error = nexis_getline(inputfile,line,buff_max);
			continue;
		}
		else if (line[0] == '*' && line[1] != '*')
			return 3; // New section found

		// Not a comment or a new section. Parse element line.
		new_elem = malloc(sizeof(struct element));

		if (!new_elem)
		{
			nexis_log("ERROR: Could not create new element object in memory\n");
			return 1;
		}

		new_node_ids = malloc(sizeof(int) * num_nodes);

		if (!new_node_ids)
		{
			nexis_log("ERROR: Could not create new element object in memory.\n");
			return 1;
		}

		new_elem->node_id = new_node_ids;





		// Parse Line.

		// Parse element id
		token = strtok(line,",");

		if (token)
		{
			new_elem->id = atoi(token);
			struct element *el_ptr;

			// Check for duplicate element IDs.
			for (int i = 0; i < df_vector_size(model->elements); i++)
			{
				el_ptr = (struct element *)df_vector_at(model->elements,i);
				if (el_ptr->id == new_elem->id)
				{
					nexis_log("ERROR at line %zu: Duplicate element id.\n", file_line);
					return 1;
				}
			}
		}

		else
		{
			// no id was found.
			nexis_log("ERROR at line %zu: Could not parse element id.\n", file_line);
			return 1;
		}

		new_elem->type = eltype;

		// Parsed element ID. Parse node IDs.

		token = strtok(NULL,",");

		i = 0;

		while (i < num_nodes)
		{
			if (!token)
				break;



			new_elem->node_id[i] = atoi(token);

			int node_exists=0;
			struct node *node_ptr;

			size_t vecsize = df_vector_size(model->nodes);

			//printf("df_vector_size: %zu\n",vecsize);

			for (size_t j = 0; j < df_vector_size(model->nodes); j++)
			{
				// printf("Loop: %zu\n", j);
				// Check if node exists.
				node_ptr = (struct node *)df_vector_at(model->nodes,j);
				//printf("elementid: %d,node_ptr->id: %d, new_elem->node_id[i]: %d\n", new_elem->id, node_ptr->id, new_elem->node_id[i]);
				if (node_ptr->id == new_elem->node_id[i])
				{
					node_exists = 1;
					break;
				}
			}

			//printf("node_exists: %d", node_exists);

			if (node_exists == 0)
			{
				nexis_log("ERROR at line %zu: Node ID does not exist\n", file_line);
				return 1;
			}

			token = strtok(NULL,",");
			i++;
		}

		if (i != num_nodes)
		{
			nexis_log("ERROR at line %zu: incorrect number of nodes.\n", file_line);
			return 1;
		}

		// AEC Receipt: EN-TPPZVVJS32

		if (!df_vector_push_back(model->elements, new_elem))
			printf("ERROR: Could not add element to vector\n");

		if (elem_set)
		{
			if (df_vector_size(elem_set->ids) == 0)
			{
				if (!df_vector_emplace_back(elem_set->ids, &new_elem->id))
					return 1;
			}
			else
			{
				for (size_t i = 0; i < df_vector_size(elem_set->ids); i++)
				{
					unsigned int id_i = *((int*)df_vector_at(elem_set->ids, i));
					if (id_i == new_elem->id)
						break;

					if ((i == df_vector_size(elem_set->ids) - 1) && (id_i != new_elem->id))
					{
						if (!df_vector_emplace_back(elem_set->ids, &new_elem->id))
							return 1;
					}

				}
			}
		}

		// Get a new line.
		error = nexis_getline(inputfile, line, buff_max);
	}
	return 0;
}

/* Parses *ELSET section.
 * Return:
 * 0  : All ok - line is left as is, and does not need to be rescanned.
 * 1  : Error
 * 2  : EOF
 * 3  : New block */
static int parse_elsets(char *line, struct model_t *model)
{
	if (!model->elsets)
		return 1;

	// line is in state
	// *ELSET, ELSET = GRAV
	// Step 1: Get rid of all the bullshit on the string.
	strip_string(line);

	// Expending at least 2 fields.
	// One is *ELSET and the other one is ELSET=name

	// number of fields to be parsed.
	int nf = number_of_fields_in_dataline(line, ',');

	/*
	 * Possible Flags for the *ELSET block
	 *
	 * ELSET=name	-	Required. Defines the name for the ELSET.
	 *
	 * GENERATE 	-	Optional. Generates the elset. Generates a warning if a generated element id doesn't
	 * 					exist rather than an error. ie soft fail. 1 10 2 will generate the set 1 3 5 7 9
	 *
	 * UNSORTED 	-	Optional. Preserve element ordering and duplicates. By default, Abaqus sorts element labels
	 *					into ascending order and removes duplicate entries. With UNSORTED, Abaqus preserves
	 * 					the order in which the elements are specified, including duplicates.
	 *
	 * INTERNAL		-	Optional. Set was generated internally by Abaqus/CAE. Flag and do nothing else.
	 *
	 * INSTANCE		-	Optional. Identifies the part instance [NOTE: UNSUPPORTED - GIVE OUT ERROR]
	 *
	 * format:
	 *
	 * *ELSET, ELSET=<name> [, GENERATE, UNSORTED, INTERNAL, INSTANCE]
	 *
	 */

	// Cheap sanity check for syntax errors.
	if (nf == 1 || nf > 5)
	{
		nexis_log("ERROR at line %zu: *ELSET block missing name or has too many options.\n"\
				  "\tExtected format *ELSET, ELSET=<name>[, GENERATE, UNSORTED, INSTANCE]", file_line);
		return 1;
	}


	// Pass 'line' to strtok.
	char *token = strtok(line, ",");

	// Read the second field
	token = strtok(NULL, ",");

	struct {
		int name		: 1;
		int generate	: 1;
		int unsorted	: 1;
		int internal	: 1;
	} elset_flags = { 0 }; // Initialise to 0 immediately

	struct set_t *elset_ptr = NULL; // local set pointer.

	do
	{
		if (!strncmp(token, "ELSET=", 6))
		{
			if (elset_flags.name == 1)
			{
				nexis_log("ERROR at line %zu: ELSET name can only be defined once."\
						  "\tExtected format *ELSET, ELSET=<name>[, GENERATE, UNSORTED, INSTANCE]", file_line);
				return 1;
			}

			char *n = strchr(token, '=') + 1; // Start of the name string
			size_t nl = strlen(n); // name length

			if (nl > 80)
			{
				nexis_log("ERROR at line %zu: ELSET name length can only be up to 80 characters.", file_line);
				return 1;
			}

			size_t number_sets = df_vector_size(model->elsets);

			for (size_t i = 0; i < number_sets; i++)
			{

				struct set_t *p = (struct set_t*)df_vector_at(model->elsets, i);

				if (!strcmp(n, p->name))
				{
					elset_ptr = p;
					elset_flags.name = 1; // Mark that the name has been parsed.
					break;
				}
			}

			if (!elset_ptr) // Set doesn't exist. Create new
			{
				if (!df_vector_emplace_back(model->elsets, NULL))
					return 1;

				elset_ptr = (struct set_t*)df_vector_back(model->elsets);
				strcpy(elset_ptr->name, n);

				//elset_ptr->ids = df_create_vector(sizeof(unsigned int), 10, NULL, NULL, NULL, NULL);

				// Check that allocation was good.
				if (!elset_ptr->set_type == NO_TYPE)
					return 1;

				elset_flags.name = 1; // Mark that the name has been parsed.
			}

		}
		else if (!strcmp(token, "GENERATE"))
		{
			elset_flags.generate = 1;
		}
		else if (!strcmp(token, "UNSORTED"))
		{
			elset_flags.unsorted = 1;
		}
		else if (!strcmp(token, "INTERNAL"))
		{
			// Set was generate internally through ABAQUS CAE.
			// Unsure what that actually means other that that.
			elset_flags.internal = 1;
		}
		else if (!strncmp(token, "INSTANCE=", 9))
		{
			nexis_log("ERROR at line %zu: Option INSTANCE is valid but unsupported in this version", file_line);
		}

		token = strtok(NULL, ",");
	} while (token);

	token = NULL; // Reset token for safety.

	// From this point there are two modes. Generative, with the GENERATE option, and simple list.
	if (elset_flags.generate)
	{
		int linelen = nexis_getline(inputfile, line, buff_max);

		/* Generative variables. |
		 * gen_var[0]	: Beginning ID
		 * gen_var[1]	: Ending ID
		 * gen_var[2]	: Increment */
		unsigned int gen_var[3];

		while (linelen > 0)
		{

			strip_string(line);
			// Check input isn't a comment
			if (line[0] == '*' && line[1] == '*' || line[0] == '\0')
			{
				linelen = nexis_getline(inputfile, line, buff_max);
				continue;
			}

			// Check if line is a new block
			if (line[0] == '*' && line[1] != '*')
			{
				sort_set(elset_ptr);
				return 3;
			}

			if (number_of_fields_in_dataline(line, ',') != 3)
			{
				nexis_log("ERROR at line %zu: invalid input.\n"\
				"\tExpected format is start, end, increment", file_line);
				return 1;
			}



			token = strtok(line,",");

			int i = 0;

			do
			{
				errno = 0;
				long temp = strtol(token, NULL, 10);

				if (errno == ERANGE)
					return 1;

				if (temp < 1 || temp > 999999999)
				{
					nexis_log("ERROR at line %zu: Invalid ID.\n", file_line);
					return 1;
				}

				gen_var[i] = (int)temp;

				token = strtok(NULL, ",");

				i++;
			} while (i < 3);

			// Parsed the line, now generate the element IDs.

			for (int id = gen_var[0]; id <= gen_var[1]; id+=gen_var[2])
			{
				if(!df_vector_push_back(elset_ptr->ids, &id))
					return 1;
			}

			linelen = nexis_getline(inputfile, line, buff_max);
		}
	}
	else
	{
		int linelen = nexis_getline(inputfile, line, buff_max);

		int end_of_block = 0; // Check if line contains the end of a block ie. doesn't end in a comma\

		do
		{

			// Check for comment.
			if (line[0] == '*' && line[1] == '*')
			{
				linelen = nexis_getline(inputfile, line, buff_max);
				continue;
			}

			// Check for new block
			if (line[0] == '*' && line[1] != '*')
			{
				// If the flag isn't set, remove duplicates and sort set
				if (!elset_flags.unsorted)
					sort_set(elset_ptr);
				return 3;
			}

			strip_string(line);

			// Non-comma terminated line. End of block
			if (line[strlen(line) - 1] != ',')
				end_of_block = 1;

			nf = number_of_fields_in_dataline(line,',');

			if (nf > 16)
			{
				nexis_log("ERROR at line %zu: Only up to 16 element IDs per line allowed.\n", file_line);
				return 1;
			}

			token = strtok(line, ",");

			for (int i = 0; i < nf; i++)
			{
				errno = 0; // Reset errno.
				long temp = strtol(token, NULL, 10);

				if (errno == ERANGE)
					return 1;

				if (temp < 1 || temp > 999999999)
				{
					nexis_log("ERROR at line %zu: Invalid ID.\n", file_line);
					return 1;
				}

				int n = (int)temp;

				df_vector_push_back(elset_ptr->ids, &n);

				token = strtok(NULL, ",");

			}


			if (end_of_block == 1)
				return 0;


			linelen = nexis_getline(inputfile, line, buff_max);

		} while (linelen > 0);

		if (linelen == -2 )
		{
			nexis_log("ERROR at line %zu: Maximum 1024 characters allowed per line\n", file_line);
			return 1; // Indicate parsing error;
		}
	
		return 0;
	}

	// If the flag isn't set, remove duplicates and sort set
	if (!elset_flags.unsorted)
		sort_set(elset_ptr);

	return 0;
}

static int parse_nsets(char *line, struct model_t *model)
{
	/*
	 * Possible Flags for the *NSET block
	 *
	 * NSET=name	-	Required. Defines the name for the NSET
	 *
	 * ELSET=name	-	Optional. Creates a nodeset from all the nodes belonging to the elements in an elset
	 *
	 * 					Example:
	 * 					** Previously defined ELSET
	 *					ELSET, ELSET=ELEMENTS_1
	 * 					1,2,3
	 *
	 * 					*NSET, NSET=NODES_1, ELSET=ELEMENTS_1
	 *
	 * GENERATE 	-	Optional. Generates the NSET. Generates a warning if a generated node id doesn't
	 * 					exist rather than an error. ie soft fail. 1 10 2 will generate the set 1 3 5 7 9
	 *
	 * UNSORTED 	-	Optional. Preserve node ordering and duplicates. By default, Abaqus sorts node labels
	 *					into ascending order and removes duplicate entries. With UNSORTED, Abaqus preserves
	 * 					the order in which the nodes are specified, including duplicates.
	 *
	 * INTERNAL		-	Optional. Set was generated internally by Abaqus/CAE. Flag and do nothing else.
	 *
	 * INSTANCE=	-	Optional. Identifies the part instance [NOTE: UNSUPPORTED - GIVE OUT ERROR]
	 *
	 * SURFACE=		-	Creates a node set from the nodes belonging to a previously defined surface. [NOTE: UNSUPPORTED - GIVE OUT ERROR]
	 *
	 *
	 * format:
	 *
	 * *NSET, NSET=<name> [,ELSET=<name>, GENERATE, UNSORTED, INTERNAL, INSTANCE, SURFACE]
	 *
	 * 				NOTE:
	 * 				-	Options SURFACE and GENERATE are mutually exclusive. ie cannot exist in the same line
	 * 				-	Options GENERATE and ELSET are mutually exclusive. ie cannot exist in the same line
	 */

	if (!model->nsets)
		return 1;

	strip_string(line);

	// get the number of fields.
	int nf = number_of_fields_in_dataline(line, ',');

	if (nf < 2 || nf > 8)
	{
		nexis_log("ERROR at line %zu: Too few or too many options."\
				  "\tExpected format *NSET, NSET=<name> [,ELSET=<name>, GENERATE, UNSORTED, INTERNAL, INSTANCE, SURFACE]\n",file_line);

		return 1;
	}

	// line to strtok
	char *token = strtok(line, ",");


	struct {
		int name		: 1;
		int elset		: 1;
		int generate 	: 1;
		int unsorted	: 1;
		int internal	: 1;
		int instance	: 1;
		int surface		: 1;
	} nset_flags = { 0 };

	// get first field
	token = strtok(NULL, ",");

	struct set_t *nset_ptr = NULL;	// nset to be filled in
	struct set_t *elset_ptr = NULL;	// elset to be used to extract nodes.

	do
	{
		if (!strncmp(token, "NSET=", 5))
		{
			if (nset_flags.name)
			{
				nexis_log("Error at line %zu: NSET name can only be defined one.\n"\
						  "\tExpected format *NSET, NSET=<name> [,ELSET=<name>, GENERATE, UNSORTED, INTERNAL, INSTANCE, SURFACE]\n", file_line);

				return 1;
			}
			char *n = strchr(token,'=') + 1;
			size_t nl = strlen(n);

			if (nl > 80)
			{
				nexis_log("ERROR at line %zu: NSET name too long. Max permitted 80 characters.\n");
				return 1;
			}
			else if (nl == 0)
				nexis_log("ERROR at line ", file_line);

			for (size_t i = 0; i < df_vector_size(model->nsets); i++)
			{
				struct set_t *temp = (struct set_t*)df_vector_at(model->nsets, i);

				if (!strcmp(n, temp->name))
				{
					nset_ptr = temp;
					break;
				}
			}

			if (!nset_ptr)
			{
				if (!df_vector_emplace_back(model->nsets, NULL))
					return 1;

				nset_ptr = (struct set_t*)df_vector_back(model->nsets);

				if (nset_ptr->set_type == NO_TYPE)
					return 1;

				strcpy(nset_ptr->name, n);
			}

			nset_flags.name = 1;
		}
		else if (!strncmp(token, "ELSET=", 6))
		{
			if (nset_flags.elset == 1)
			{
				nexis_log("ERROR at line %zu: Only one source *ELSET may be used.\n"\
						  "\tExpected format *NSET, NSET=<name> [,ELSET=<name>, GENERATE, UNSORTED, INTERNAL, INSTANCE, SURFACE]\n", file_line);

				return 1;
			}

			char *n = strchr(token, '=') + 1;

			size_t nl = strlen(token);

			if (nl == 0 || nl > 80)
			{
				nexis_log("ERROR at line %zu: Invalid ELSET name. Max 80 characters."\
						  "\tExpected format *NSET, NSET=<name> [,ELSET=<name>, GENERATE, UNSORTED, INTERNAL, INSTANCE, SURFACE]\n", file_line);

				return 1;
			}

			//
			for (size_t i = 0; i < df_vector_size(model->elsets); i++)
			{
				struct set_t *ptr = (struct set_t*)df_vector_at(model->elsets,i);
				if (!strcmp(n, ptr->name))
				{
					elset_ptr = ptr;
					break;
				}
			}

			// Check that the name has been set.
			if (!elset_ptr)
			{
				nexis_log("Error at line %zu: ELSET %s was not found.\n", file_line, n);
				return 1;
			}


			nset_flags.elset = 1;
		}
		else if (!strcmp(token, "GENERATE"))
		{
			nset_flags.generate = 1;
		}
		else if (!strcmp(token, "UNSORTED"))
		{
			nset_flags.unsorted = 1;
		}
		else if (!strcmp(token, "INTERNAL"))
		{
			nset_flags.internal = 1;
		}
		else if (!strncmp(token, "INSTANCE=", 9))
		{
			nset_flags.instance = 1;

			nexis_log("ERROR at line %zu: INSTANCE option is valid but not yet supported.\n", file_line);
			return 1;
		}
		else if (!strncmp(token, "SURFACE=", 8))
		{
			nset_flags.surface = 1;

			nexis_log("ERROR at line %zu: SURFACE option is valid but not yet supported.\n", file_line);
			return 1;
		}

		// Parse options
		token = strtok(NULL, ",");
	} while (token);

	if (!nset_flags.name)
	{
		nexis_log("ERROR at line %zu: NSET requires name.\n"\
				  "\tExpected format *NSET, NSET=<name> [,ELSET=<name>, GENERATE, UNSORTED, INTERNAL, INSTANCE, SURFACE]\n", file_line);

		return 1;
	}

	if (nset_flags.generate && nset_flags.elset)
	{
		nexis_log("ERROR at line %zu: *NSET options GENERATE and ELSET= cannot be used together.\n", file_line);
		return 1;
	}

	if (nset_flags.unsorted && nset_flags.surface)
	{
		nexis_log("ERROR at line %zu: *NSET options SURFACE= and UNSORTED cannot be used together.\n", file_line);
		return 1;
	}

	if (nset_flags.elset && nset_flags.unsorted)
	{
		nexis_log("ERROR at line %zu: *NSET options ELSET= and UNSORTED cannot be used together.\n", file_line);
		return 1;
	}

	if (nset_flags.elset)
	{
		// Read nodes from elset

		for (size_t i = 0; i < df_vector_size(elset_ptr->ids); i++)
		{
			// Get element from id list
			unsigned int elem_id = *(unsigned int*)df_vector_at(elset_ptr->ids, i);

			struct element* elem = get_element_by_id(model->elements, elem_id);

			printf("id: %u, number of nodes: %d\n", elem->id, number_of_required_nodes(elem->type));

			if (elem->type == T3D2)
				printf("Type is T3D2.\n");
			else if (elem->type == S8)
				printf("Type is S8.\n");
			else if (elem->type == S8R)
				printf("Type is S8R.\n");

			if (!elem)
			{
				nexis_log("ERROR at line %zu: While parsing NSET %s.\n"\
						  "\tElement %d, defined as part of ELSET %s is not defined\n",
						  file_line, nset_ptr->name, *((int*)df_vector_at(elset_ptr->ids, i)), elset_ptr->name);

				return 1;
			}

			// Push back all nodes belonging to that element.
			for (int j = 0; j < number_of_required_nodes(elem->type); j++)
			{
				unsigned int n_id = elem->node_id[j];


				if (!df_vector_push_back(nset_ptr->ids,&n_id))
					return 1;
			}

		}

		sort_set(nset_ptr);

		return 0; // Normal end to function.
	}
	else if (nset_flags.generate)
	{
		// Generate nodes
		int linelen = nexis_getline(inputfile, line, buff_max);

		/* Generative variables. |
		 * gen_var[0]	: Beginning ID
		 * gen_var[1]	: Ending ID
		 * gen_var[2]	: Increment */
		unsigned int gen_var[3];

		while (linelen > 0)
		{

			strip_string(line);
			// Check input isn't a comment
			if (line[0] == '*' && line[1] == '*' || line[0] == '\0')
			{
				linelen = nexis_getline(inputfile, line, buff_max);
				continue;
			}

			// Check if line is a new block
			if (line[0] == '*' && line[1] != '*')
				return 3;

			if (number_of_fields_in_dataline(line, ',') != 3)
			{
				nexis_log("ERROR at line %zu: invalid input.\n"\
				"\tExpected format is start, end, increment", file_line);
				return 1;
			}



			token = strtok(line,",");

			int i = 0;

			do
			{
				errno = 0;
				long temp = strtol(token, NULL, 10);

				if (errno == ERANGE)
					return 1;

				if (temp < 1 || temp > 999999999)
				{
					nexis_log("ERROR at line %zu: Invalid ID.\n", file_line);
					return 1;
				}

				gen_var[i] = (int)temp;

				token = strtok(NULL, ",");

				i++;
			} while (i < 3);

			// Parsed the line, now generate the element IDs.

			for (int id = gen_var[0]; id <= gen_var[1]; id+=gen_var[2])
			{
				if(!df_vector_push_back(nset_ptr->ids, &id))
					return 1;
			}

			linelen = nexis_getline(inputfile, line, buff_max);
		}
	}
	else
	{
		int linelen = nexis_getline(inputfile, line, buff_max);

		int end_of_block = 0; // Check if line contains the end of a block ie. doesn't end in a comma\

		do
		{

			// Check for comment.
			if (line[0] == '*' && line[1] == '*')
			{
				linelen = nexis_getline(inputfile, line, buff_max);
				continue;
			}

			// Check for new block
			if (line[0] == '*' && line[1] != '*')
			{
				// If the flag isn't set, remove duplicates and sort set
				if (!nset_flags.unsorted)
					sort_set(nset_ptr);
				return 3;
			}

			strip_string(line);

			// Non-comma terminated line. End of block
			if (line[strlen(line) - 1] != ',')
				end_of_block = 1;

			nf = number_of_fields_in_dataline(line,',');

			if (nf > 16)
			{
				nexis_log("ERROR at line %zu: Only up to 16 node IDs per line allowed.\n", file_line);
				return 1;
			}

			token = strtok(line, ",");

			for (int i = 0; i < nf; i++)
			{
				errno = 0; // Reset errno.
				long temp = strtol(token, NULL, 10);

				if (errno == ERANGE)
					return 1;

				if (temp < 1 || temp > 999999999)
				{
					nexis_log("ERROR at line %zu: Invalid ID.\n", file_line);
					return 1;
				}

				int n = (int)temp;

				df_vector_push_back(nset_ptr->ids, &n);

				token = strtok(NULL, ",");

			}


			if (end_of_block == 1)
				return 0;


			linelen = nexis_getline(inputfile, line, buff_max);

		} while (linelen > 0);

		if (linelen == -2 )
		{
			nexis_log("ERROR at line %zu: Maximum 1024 characters allowed per line\n", file_line);
			return 1; // Indicate parsing error;
		}

		return 0;
	}



	return 0;
}


static int parse_materials(char *line, struct model_t *model)
{
	/*
	 * *DENSITY is part of the *MATERIAL block. It is optional, but if it included, it MUST be the first block
	 *
	 * *ELASTIC is also part of the *MATERIAL block technically optional, because abaqus can run a ridiculous
	 * amount of stuff. Defines the elastic material properties, such as the elastic modulus, and poisson's ratio'
	 *
	 *
	 *
	 */

	char *name = strstr(line, "NAME=");
	if (name == NULL) // Name parameter is not present
	{
		nexis_log("ERROR at line %zu: *MATERIAL requires NAME=\n", file_line);
		return 1;
	}

	name += strlen("NAME=");
	size_t name_len = strcspn(name, ",");

	if (name_len > 80 || name_len == 0)
	{
		nexis_log("ERROR at line %zu: Material name length of %zu, not between 1 and 80\n", file_line, name_len);
		return 1;
	}

	struct material mat = {0};
	memcpy(mat.name, name, name_len);

	// This line reads the line after *Material, so we need to get the material name before hand
	int len = nexis_getline(inputfile, line, buff_max);

	int result = 0;
	while (len > 0 && result == 0) 
	{
		strip_string(line);

		// Not a comment 
		if (line[0] == '*' && line[1] != '*')
		{
			if (strncmp("*DENSITY", line, 8) != 0 && strncmp("*ELASTIC", line, 8) != 0)
			{
				result = 3;
				break;
			}
			
			if (strncmp(line, "*DENSITY", 8) == 0)
			{
				if (nexis_getline(inputfile, line, buff_max) <= 0)
				{
					nexis_log("ERROR at line %zu: *DENSITY has no data line\n", file_line);
					return 1;
				}

				strip_string(line);

				char *endptr;
				mat.rho = strtod(line, &endptr);

				if (endptr == line) // Nothing was read
				{
					nexis_log("ERROR at line %zu: Invalid density\n", file_line);
					return 1;
				}
			}
			else if (strncmp(line, "*ELASTIC", 8) == 0)
			{
				if (nexis_getline(inputfile, line, buff_max) <= 0)
				{
					nexis_log("ERROR at line %zu: *ELASTIC has no data line\n", file_line);
					return 1;
				}

				strip_string(line);

				char *endptr;

				// Elastic modulus
				mat.E_mod = strtod(line, &endptr);

				if (endptr == line || *endptr != ',')
				{
					nexis_log("ERROR at line %zu: Invalid elastic modulus\n", file_line);
					return 1;
				}

				// Poisson's Ratio
				char *startptr = endptr + 1;
				mat.v = strtod(startptr, &endptr);

				if (startptr == endptr || (*endptr != ',' && *endptr != '\0'))
				{
					nexis_log("ERROR at line %zu: Invalid poisson's ratio\n", file_line);
					return 1;
				}

				// Shear modulus -- Calculated instead of read
				mat.G_mod = mat.E_mod / (2.0 * (1.0 + mat.v));
			}
		}
		
		len = nexis_getline(inputfile, line, buff_max);
	}

	if (len == -2)
		return 1;

	if (!df_vector_push_back(model->materials, &mat))
		return 1;

	// printf("%s: E=%f rho=%f v=%f\n", mat.name, mat.E_mod, mat.rho, mat.v);

	return result;
}

static int parse_sections(char *line, struct model_t *model)
{
	return 0;
}

/*
Return Codes:
0: OK
1: not ok*/
int parse_input_file(char *filename, struct model_t *model)
{
	// At no point will model be unallocated, as there are checks before this function is called.
	// Therefore, no need to check it
	if (!filename)
		return -1;

	inputfile = fopen(filename, "r");

	if (!inputfile)
		return -1;

	// Top level blocks read by this function.
	const size_t number_blocks = 9;
	struct block blocks[] =
	{
		// Model definition
		{"*HEADING", parse_heading},
		{"*NODE", parse_nodes},
		{"*ELEMENT", parse_elements},
		{"*ELSET", parse_elsets},
		{"*NSET", parse_nsets},

		// Materials
		{"*MATERIAL", parse_materials},

		// Removed space. Need to sort out strip string
		{"*SOLIDSECTION", parse_sections},
		{"*BEAMSECTION", parse_sections},
		{"*SHELLSECTION", parse_sections},

	};


	// Reset line counter.
	file_line = 0;

	// line bufer to parse into.
	char linebuf[buff_max];

	// State sequence when parsing.

	nexis_log("Begin parsing input deck.\n");

	int error = 0;

	int linelen = 0;
	int read_next_line = 1;

	while (1)
	{
		// Only read a new line if the previous parser hasn't
		// already read the next section header.
		if (read_next_line)
		{
			linelen = nexis_getline(inputfile, linebuf, buff_max);

			if (linelen == -1)
				break;

			if (linelen == -2)
			{
				nexis_log("ERROR at line %zu: Input line too long.\n", file_line);
				return -1;
			}
		}

		// Default behaviour: read another line next iteration.
		read_next_line = 1;

		// Remove whitespace.
		strip_string(linebuf);

		// Ignore comments and empty lines.
		if ((linebuf[0] == '*' && linebuf[1] == '*') ||
			strlen(linebuf) == 0)
		{
			continue;
		}

		// Identify a new block.
		if (linebuf[0] == '*' && linebuf[1] != '*')
		{
			char *c = strchr(linebuf, ',');

			if (c)
				*c = '\0';

			int found = 0;

			for (size_t i = 0; i < number_blocks; i++)
			{
				if (!strcmp(linebuf, blocks[i].title))
				{
					if (c)
						*c = ',';

					// Only used for debug
					// printf("Found parsing function for card: %s\n", blocks[i].title);

					error = blocks[i].parser_fun(linebuf, model);

					if (i == 1)
						printf("Error: %d\n", error);

					found = 1;
					break;
				}
			}

			if (!found)
			{
				nexis_log("ERROR at line %zu: Card %s not recognised.\n",
						  file_line, linebuf);
				return 1;
			}

			if (error == 3)
			{
				// The parser has already read the next section header.
				// Process linebuf again without reading another line.
				read_next_line = 0;
				continue;
			}

			if (error == 0)
				continue;

			return -1;
		}

		// Unexpected data outside a recognised section.
		nexis_log("ERROR at line %zu: invalid input\n", file_line);
		return 1;
	}

}
