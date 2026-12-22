#ifndef DF_LINALG_H
#define DF_LINALG_H

#include "df_matrix.h"

#include <stddef.h>


/* Gaussian Elimination: Solves Ax = B, for x.
 * Returns a matrix if successfull.
 * Returns NULL if not successfull. */
int df_gaussian_elim(struct df_matrix *A, struct df_matrix *B);

#endif // DF_LINALG_H
