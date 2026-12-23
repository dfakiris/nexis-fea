#ifndef NEXIS_INPUT_PARSER_H
#define NEXIS_INPUT_PARSER_H

#include "common_defs.h"
#include "nexis_logging.h"
#include "df-containers/df_vector.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

// Contains exposes functions related to parsing the input file


int parse_input_file(char *filename, struct model_t *model);

#endif
