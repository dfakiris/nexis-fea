#ifndef DF_MATRIX_H
#define DF_MATRIX_H

#include <stddef.h>
#include <stdlib.h>

/* df_matrix is an implementation of a matrix for the purposes of
 * numerical analysis.
 *
 * This header only defines the most basic '
 *
 * Author: Dimos Fakiris, 2026.
 *
 * Assumption: Matrix size doesn't change after allocation. ie no columns
 * or rows are added. With this assumption in mind:
 * 		- This library has been design to be light on resources & & cpu cycles
 * 			as possible. Therefore it is the programmer's responsibility to
 * 			ensure that objects passed into functions are allocated.
 *		- assert() is used to check certain things such as allocation for
 * 			debug builds. For production/optimised builds, define NDEBUG
 * 			to eliminate the assert() checks.
 */

// Matrix object
struct df_matrix;

/* Allocator function
	in_rows		:	Number of rows in matrix
	in cols		:	Number of clumns in matrix

	Returns pointer to df_matrix if allocated successfully,
		Null if there's allocation errors.'
*/
struct df_matrix* df_mtx_alloc(size_t in_rows, size_t in_cols);

/* Deallocates and sets mtx to NULL.*/
void df_mtx_free(struct df_matrix ** mtx);

/* Returns the number of rows in the matrix. */
size_t df_mtx_rows(struct df_matrix *mtx);

/* Returns the number of columns in the matrix. */
size_t df_mtx_columns(struct df_matrix *mtx);

/* Returns true if mtx is orthogonal, false if not orthogonal. */
int df_mtx_square(struct df_matrix *mtx);

/* function to edit a (row,col) on the matrix (counting starts at 0). */
void df_mtx_set(struct df_matrix *mtx, size_t row, size_t col, double val);

/* Returns the value of mtx at row,col (counting starts at 0) */
double df_mtx_get(const struct df_matrix *mtx, size_t row, size_t col);

/* Adds matrix mtx1 and mtx2 together. Returns NULL if any error. */
struct df_matrix* df_mtx_add(const struct df_matrix *mtx1, const struct df_matrix *mtx2);

/* Subtracts mtx2 from mtx1. */
struct df_matrix* df_mtx_subtract(const struct df_matrix *mtx1, const struct df_matrix *mtx2);

/* multiplies constant cwith matrix mtx. */
struct df_matrix* df_mtx_const_multiply(const struct df_matrix *mtx, const double c);

/* multiplies mtx1 with mtx2. -> [mtx1][mtx2]. Rows of mtx2 MUST equal the columns of mtx1 */
struct df_matrix* df_mtx_multiply(const struct df_matrix *mtx1, const struct df_matrix *mtx2);

/* Transposes matrix. Does not have to be square. */
struct df_matrix* df_mtx_transpose(const struct df_matrix *mtx);

/* Swaps r1 and r2. Returns true if successful, false if unsuccessful */
int df_mtx_row_swap(const struct df_matrix* mtx, const size_t r1, const size_t r2);

/* Scales row r by scale factor s.
 * Returns true if successful, false in unsuccessful. */
int df_mtx_row_scale(struct df_matrix* mtx, const size_t r, const double s);

/* r1 = r1+r2*s
 * Returns 0 on failure, 1 on success. */
int df_mtx_row_add(struct df_matrix* mtx, const size_t r1, const size_t r2, const double s);


#endif // DF_MATRIX_H
