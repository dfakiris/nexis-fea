#ifndef NEXIS_LOGGING_H
#define NEXIS_LOGGING_H

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdarg.h>
#include <unistd.h>
#include <string.h>

// Return values:
// 0	: OK
// 1	: do not override existing file
// 2	: could not open log file.
int open_log_file(const char *filename);

// Return values
// 0	: OK
// 1	: Not ok
int nexis_log(const char *fmt, ...);

// Return values
// 0	: OK
// 1	: Not ok
int nexis_log_error(const char *fmt, ...);

// Return values
// 0	: OK
// 1	: Not ok
int nexis_log_note(const char *fmt, ...);

void close_log_file();

#endif
