#include "input_parser.h"

// maximum buffer size.
static const int buff_max = 1024;

// Handle to input deck being processed.
static FILE *inputfile;

// Input file tags
const char token_heading[]		= "*HEADING";	// length: 8
const char token_node[]			= "*NODE";		// length: 5
const char token_elements[]		= "*ELEMENT";	// length: 8
const char token_materials[]	= "*MATERIAL";	// length: 9
const char token_density[]		= "*DENSITY";	// length: 8
const char token_elastic[]		= "*ELASTIC";	// length: 8
const char token_elset[]		= "*ELSET";		// length: 6
const char token_nset[]			= "*NSET";		// length: 5

// Tags used within each * line.
const char tag_nset[]			= "NSET";		// length: 4
const char tag_system[]			= "SYSTEM";		// length: 6
const char tag_input[]			= "INPUT";		// length: 5
const char tag_elset[]			= "ELSET";		// length: 5

// Element types
const char eltype_truss[]		= "TRUSS";		// length: 5
const char eltype_beam[]		= "BEAM";		// length: 4
const char eltype_quad[]		= "QUAD";		// length: 4
const char eltype_quadr[]		= "QUADR";		// length: 5
const char eltype_tri[]			= "TRI";		// lengthL 3

size_t file_line;

struct el_num_nodes_t
{
	enum elem_type_t type;
	int num_nodes;
};

struct el_num_nodes_t el_num_nodes[] = {
						{ BAR	, 2	},
						{ BEAM	, 2	},
						{ S4	, 4 },
						{ S4R	, 4	},
						{ S3	, 3	} };

// parse state. Used to check out what state the parser is in.
enum parse_state
{
	PARSE_BEGIN		= 0,
	PARSE_HEADING	= 1,
	PARSE_NODES		= 2,
	PARSE_ELEMENTS	= 3,
	PARSE_MATERIALS	= 4
};

/* Strips white space from string. Inclusive of ' ' and '\t'.
 * String must be '\0' terminated for this to work.  */
static void strip_string(char *str)
{
	if (str)
	{
		int i = 0;
		int j = 0;
		while (str[i] != '\0')
		{
			if (str[i] != ' ' && str[j] != '\t')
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
static void process_heading()
{
	nexis_log("In process_heading(). Nothing to do.\n");
}

/* Parses *NODE section.
 * Return:
 * 0  : All ok - line is left as is, and does not need to be rescanned.
 * 1  : New section found
 * 2  : EOF
 * -1 : parsing error. */
static int process_nodes(char *line, DF_CVECTOR *nodes, DF_CVECTOR *nsets)
{
	if (!nodes || !nsets)
		return 1;

	// parse node options

	/* The function starts with line in the following state: *NODE,NSET=ALL_NODES
		Prior to calling this function, it has been confirmed that the line begins
		with *NODE using strncmp(). strtok is uninitialised. */

	int has_nset = 0;
	int has_system = 0;

	char *token = strtok(line,","); // Get the start of the line

	/* Check if there are options */
	token = strtok(NULL, ",");

	if (token) // there is an option
	{
		do
		{
			if (strncmp(token,"NSET=",5) == 0)
			{
				// has nset
				has_nset = 1;
				// Create nset.
			}
			else if (strncmp(token,"SYSTEM=",7) == 0)
			{
				has_system = 1;
				// error as systems are not supported yet.
			}
			else
			{
				nexis_log("ERROR at line %u: Unsupported option found\n", file_line);
				return -1;
			}
			token = strtok(NULL, ",");
		} while (token);
	}


	int error = nexis_getline(inputfile, line, buff_max); // erorcode from nexis_getline.

	size_t i; // General helper variable to not allocate on each loop.

	struct node new_node;


	char *startptr, *endptr;

	while (error > 0)
	{
		// Remove white space
		strip_string(line);

		// Check for comment or new section.
		if ((line[0] == '*' && line[1] == '*') || strlen(line)==1)
		{
			// Comment. Get a new line and get to the top of the loop.
			error = nexis_getline(inputfile,line,buff_max);
			continue;
		}
		else if (line[0] == '*' && line[1] != '*')
			return 1; // New section that isn't this *NODE section

		// Not a comment and not a new section. Parse.

		i = 0; // Reset counter.

		new_node.id = 0; // Reset new node id.

		// String parsing pointers.
		startptr = NULL;
		endptr = NULL;


		// Parse ID.
		while (line[i] != ',')
			i++;

		line[i] = '\0';
		new_node.id = atoi(line);
		line[i] = ',';


		startptr = line + i+1;

		// x position of node.
		new_node.pos[0] = strtod(startptr, &endptr);

		if (startptr == endptr || *endptr == '\0')
			return -1;

		// y position of node
		startptr = endptr + 1;
		new_node.pos[1] = strtod(startptr, &endptr);

		if (startptr == endptr || *endptr == '\0')
			return -1;

		// z position of node
		startptr = endptr + 1;
		new_node.pos[2] = strtod(startptr, &endptr);

		if (startptr == endptr || *endptr != '\n')
			return -1;

		const size_t n = df_vector_size(nodes);

		if (n > 0)
		{
			struct node *nd;
			for (size_t i = 0; i < n; i++)
			{
				nd = df_vector_at(nodes,i);
				if (nd->id == new_node.id)
				{
					nexis_log("Error at line %zu while parsing node %zu. Node id already exists. Terminating.\n", file_line, new_node.id);
					if (nexis_flags.flag_quiet == 0)
						printf("Error at line %zu while parsing node %zu. Node id already exists. Terminating.\n", file_line, new_node.id);
					return -1;
				}
			}

		}

		if (!df_vector_push_back(nodes, &new_node))
			printf("Couldn't add node to vector"); // Change error output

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
		return -1;
	}
}

/* Parses *ELEMENT section.
 * Return:
 * 0  : All ok - line is left as is, and does not need to be rescanned.
 * 1  : New section found
 * 2  : EOF
 * -1 : parsing error. */
static int process_elements(char *line, DF_CVECTOR *nodes, DF_CVECTOR *elements, DF_CVECTOR *elsets)
{
	if (!elements || !elsets)
		return -1;

	int has_elset = 0;
	struct element_set *new_elset = NULL;
	enum elem_type_t eltype = NO_TYPE;

	char *token = strtok(line,","); // check if options exist. First time strtok returns the start of the line.


	//token = strtok(NULL,","); // Options exist if token != NULL.

	token = strtok(NULL,",");

	int num_nodes;

	if (token)
	{
		do
		{
			if (strncmp(token,"ELSET=",6) == 0)
			{
				// has nset
				has_elset = 1;
				// Create nset.
				char *elset_name = token + 6;

				new_elset = malloc(sizeof(struct element_set));
				if (!new_elset)
				{
					nexis_log("ERROR: Couldn't create new element set.\n");
					return -1;
				}
				new_elset -> name = elset_name;



			}
			else if (strncmp(token,"Type=",5) == 0)
			{
				if (strncmp(token, "Type=S4R",8) == 0)
				{
					// Section has S4R elements
					eltype = S4R;
				}
				else if (strncmp(token, "Type=S4", 7) == 0)
				{
					// Section has S4 elements
					eltype = S4;
				}
				else if (strncmp(token, "Type=S3", 7) == 0)
				{
					// Section has S3 elements
					eltype = S3;
				}
				else if (strncmp(token, "Type=BAR", 8) == 0)
				{
					// Section has BAR elements
					eltype = BAR;
				}
				else if (strncmp(token, "Type=BEAM", 9) == 0)
				{
					// Section has BEAM elements
					eltype = BEAM;
				}
			}
			token = strtok(NULL,",");
		} while (token);
	}

	if (eltype == NO_TYPE)
	{
		// "TYPE" tag has not been defined.
		nexis_log("ERROR at line %zu: *ELEMENT line does not specify an element type\n", file_line);
		return -1;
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
		if ((line[0] == '*' && line[1] == '*') || strlen(line)==1)
		{
			// Comment. Get a new line and get to the top of the loop.
			error = nexis_getline(inputfile,line,buff_max);
			continue;
		}
		else if (line[0] == '*' && line[1] != '*')
			return 1; // New section found

		// Not a comment or a new section. Parse element line.
		new_elem = malloc(sizeof(struct element));

		if (!new_elem)
		{
			nexis_log("ERROR: Could not create new element object in memory\n");
			return -1;
		}

		new_node_ids = malloc(sizeof(int) * num_nodes);

		if (!new_node_ids)
		{
			nexis_log("ERROR: Could not create new element object in memory.\n");
			return -1;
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
			for (int i = 0; i < df_vector_size(elements); i++)
			{
				el_ptr = (struct element *)df_vector_at(elements,i);
				if (el_ptr->id == new_elem->id)
				{
					nexis_log("ERROR at line %zu: Duplicate element id.\n", file_line);
					return -1;
				}
			}
		}

		else
		{
			// no id was found.
			nexis_log("ERROR at line %zu: Could not parse element id.\n", file_line);
			return -1;
		}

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

			size_t vecsize = df_vector_size(nodes);

			//printf("df_vector_size: %zu\n",vecsize);

			for (size_t j = 0; j < df_vector_size(nodes); j++)
			{
				// printf("Loop: %zu\n", j);
				// Check if node exists.
				node_ptr = (struct node *)df_vector_at(nodes,j);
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
				return -1;
			}

			token = strtok(NULL,",");
			i++;
		}

		if (i != num_nodes)
		{
			nexis_log("ERROR at line %zu: incorrect number of nodes.\n", file_line);
			return -1;
		}

		if (!df_vector_push_back(elements, new_elem))
			printf("ERROR: Could not add element to vector\n");

		// Get a new line.
		error = nexis_getline(inputfile, line, buff_max);
	}
	return 0;
}

/*
Return Codes:
0: OK
1: not ok*/
int parse_input_file(char *filename, DF_CVECTOR *nodes, DF_CVECTOR *elements, DF_CVECTOR *nsets, DF_CVECTOR *elsets)
{
	if (!filename || !nodes || !elements)
		return -1;

	inputfile = fopen(filename, "r");

	if (!inputfile)
		return -1;

	// Reset line counter.
	file_line = 0;

	// line bufer to parse into.
	char linebuf[buff_max];

	// State sequence when parsing.
	int states[] = {PARSE_BEGIN, PARSE_NODES, PARSE_ELEMENTS, PARSE_MATERIALS};

	// Current parse state.
	int pstate = PARSE_BEGIN; // Initialise the parser.

	nexis_log("Begin parsing input deck.\n");

	int error = 0;

	int linelen = nexis_getline(inputfile, linebuf, buff_max);

	while (linelen >=0)
	{
		strip_string(linebuf);

		if ((linebuf[0] == '*' && linebuf[1] =='*') || strlen(linebuf) == 1)
		{
			linelen = nexis_getline(inputfile, linebuf, buff_max);
			continue;
		}

		if (linebuf[0] == '*') // find section
		{

			if (!strncmp(linebuf, token_heading, 8))
			{
				// Parsing *HEADING Section
				if (pstate != PARSE_BEGIN)
				{
					nexis_log("ERROR: *HEADING section MUST be the first section of the input deck\n");
					return 1;
				}
				pstate = PARSE_HEADING;
				process_heading();
			}
			else if (!strncmp(linebuf,token_node,5))
			{
				// Parsing *NODE section
				if (pstate != PARSE_BEGIN && pstate != PARSE_HEADING)
				{
					nexis_log("ERROR: *NODE section must be either the first secion, or immediately after *HEADING\n");
					return 1;
				}
				pstate = PARSE_NODES;

				// nexis_log("Begin processing nodes\n");
				error = process_nodes(linebuf, nodes, nsets);

				if (error != 0 && error != 1)
				{
					nexis_log("ERROR: Could not parse *NODE. Check input file\n");
					fclose(inputfile);
					return 1;
				}
				else if (error == 1)
				{
					const size_t number_nodes = df_vector_size(nodes);

					nexis_log("%zu nodes were read and are listed below\n", number_nodes);
					struct node *nptr = NULL;

					nexis_log("      Node ID      x-coord      y-coord      z-coord\n");
					for (size_t i = 0; i < number_nodes; i++)
					{
						nptr = df_vector_at(nodes,i);

						nexis_log("%13zu      %11.6e      %11.6e      %11.6e\n", nptr->id, nptr->pos[0], nptr->pos[1], nptr->pos[2]);
					}
					continue;
				}
			}
			else if (!strncmp(linebuf,token_elements, 8))
			{
				// Parsing *ELEMENT Section
				if (pstate != PARSE_NODES && pstate != PARSE_ELEMENTS)
				{
					nexis_log("ERROR: *ELEMENT section must be after *NODE or after *ELEMENT\n");
					fclose(inputfile);
					return 1;
				}
				pstate = PARSE_ELEMENTS;

				nexis_log("Begin processing elements\n");
				error = process_elements(linebuf, nodes, elements, elsets);
				if (error != 0 && error != 1)
				{
					nexis_log("ERROR: Could not parse *ELEMENT. Check input file\n");
					fclose(inputfile);
					return 1;
				}
				else if (error == 1)
				{
					// Print parsed elements
					const size_t number_elements = df_vector_size(elements);

					nexis_log("%zu elements were read and are listed below\n", number_elements);
					struct element *eptr = NULL;


					nexis_log("   Element ID\n");
					for (size_t i = 0; i < number_elements; i++)
					{
						eptr = df_vector_at(elements, i);

						nexis_log("%13zu\n", eptr->id);
					}
					continue;
				}

			}
			// else if (strncmp(linebuf,token_materials, 9)) // *MATERIAL
			// {
			// 	if (pstate != PARSE_ELEMENTS)
			// 	{
			// 		nexis_log("ERROR: *MATERIAL section must be after *ELEMENT\n");
			// 		fclose(inputfile);
			// 		return 1;
			// 	}
			// 	pstate = PARSE_MATERIALS;
			// 	// parse_materials
			// }
		}

		linelen = nexis_getline(inputfile, linebuf, buff_max);
	}


}
