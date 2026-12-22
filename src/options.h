#ifndef NEXIS_OPTIONS_H
#define NEXIS_OPTIONS_H


#include "df-containers/df_vector.h"
#include "common_defs.h"

#include <stddef.h> // size_t
#include <string.h>	// strcmp, strncmp
#include <stdio.h>	// printf
#include <stdlib.h> // malloc
#include <unistd.h> // access()
#include <errno.h>  // errno



int process_options(int argc, char *argv[], char **jobfile);


#endif
