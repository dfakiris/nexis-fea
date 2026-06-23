#ifndef NEXIS_COMMON_DEFS_H
#define NEXIS_COMMON_DEFS_H

enum elem_type;

struct node;

struct element;

int number_of_required_nodes(enum elem_type typ);

int process_options(int argc, char *argv[]);

#endif /* NEXIS_COMMON_DEFS_H */
