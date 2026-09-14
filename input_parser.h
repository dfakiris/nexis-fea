#ifndef NEXIS_INPUT_PARSER_H
#define NEXIS_INPUT_PARSER_H

#include "common_defs.h"
#include "nexis_logging.h"
#include "df-containers/df_vector.h"

#include <stdlib.h>
#include <string.h>

// Contains exposes functions related to parsing the input file


int parse_input_file(char *filename, DF_CVECTOR *nodes, DF_CVECTOR *elements, DF_CVECTOR *nsets, DF_CVECTOR *elsets);

#endif
