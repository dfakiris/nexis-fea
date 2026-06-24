#ifndef NEXIS_OPTIONS_H
#define NEXIS_OPTIONS_H

#include <stdio.h>
#include <string.h>

#include "df_vector.h"

extern unsigned int flags;

enum {
	FLAG_CHECKONLY 	= 	1u << 0,	// 0001
	FLAG_QUIET		= 	1u << 1		// 0010
};

int process_options(int argc, char *argv[]);

void set_flag(unsigned int *bitfield, unsigned int flag);

void clear_flag(unsigned int *bitfield, unsigned int flag);

int check_flag(unsigned int *bitfield, unsigned int flag);


#endif
