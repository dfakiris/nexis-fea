#include "df_linear_algebra.h"

/* To do
 * Reduce floating point instability.
 * Currently, numbers that are less than 1e-12 or so, are not filtered out
 * if a division by that small a number is completed, then the error will be amplified
 * in further steps by a large magnitude */

/* Helper function for df_gaussian_elim that
 * removes all zeroes from the diagonal.  */
static int df_set_diagonal_row(struct df_matrix *A, struct df_matrix *B)
{
	if (!A || !df_mtx_square(A) || !B || df_mtx_columns(B) != 1 || df_mtx_rows(A) != df_mtx_rows(B))
		return 0;

	size_t rows_max = df_mtx_rows(A);

	size_t i = 0;

	while (i < rows_max)
	{
		if (df_mtx_get(A, i, i) != 0)
		{
			i++;
			continue;
		}

		if (i + 1 == rows_max)
		{
			// working on the last row.
			size_t j = i - 1;

			while (j >= 0)
			{
				if (df_mtx_get(A, i, j) != 0 && df_mtx_get(A, j, i) != 0) // Check that both spots that would be placed at (i,i) and (j.j) don't have 0.
				{
					df_mtx_row_swap(A, i, j);
					df_mtx_row_swap(B, i, j);
					break;
				}
				j--;

				if (j == -1) // gone past through the first row and not found a suitable replacement. Fail.
					return -1;
			}
		}
		else
		{
			// Not working on the last row.
			size_t j = i + 1; // new row variable pointing to the next row..

			while (j < rows_max)
			{
				if (df_mtx_get(A, j, i) != 0)
				{
					df_mtx_row_swap(A, i, j);
					df_mtx_row_swap(B, i, j);
					break;
				}

				j++;

				if (j == rows_max) // gone past through the last line and not found a replacement. Fail.
					return -1;
			}
		}


		i++;
	}

	return 1;
}


/* Gaussian Elimination Function. Solves Ax = B.
 * Does not require back-substitution
 *
 * Return Values
 * -1	A or B is not allocated.
 *  0	No issues.
 *  1	A and B have differing number of rows
 *  2	A is not square
 * 	3	B has more than one column.
 *  4	Zeroes cannot be eliminated from the diagonal
 */
int df_gaussian_elim(struct df_matrix *A, struct df_matrix *B)
{
	if ( !A || !B )
		return -1;

	/* A and B must have the same number of rows
	 * and A must be square. */
	if (df_mtx_rows(A) != df_mtx_rows(B))
		return 1;

	if (!df_mtx_square(A))
		return 2;

	if (df_mtx_columns(B) != 1)
		return 3;

	// Check that the diagonal is has no zeroes

	if (df_set_diagonal_row(A, B) != 1)
		return 4;

	// Scale the frist row to make (0,0) equal to 1.
	double s = 1.0 / df_mtx_get(A, 0, 0);


	df_mtx_row_scale(A, 0, s);
	df_mtx_row_scale(B, 0, s);


	size_t edge_size = df_mtx_rows(A);

	// Begin scaling the rows
	// i	- column.
	// j	- row.
	// r0	- pivot value
	// rx	- row x value
	// s	- scaling factor.

	double r0 = 0.0;
	double rx = 0.0;
	s = 0.0;



	// Upper triangle
	for (size_t i = 0; i < edge_size; i++)
	{
		r0 = df_mtx_get(A, i, i);

		for (size_t j = i + 1; j < edge_size; j++)
		{
			rx = df_mtx_get(A, j, i);
			s = -(rx / r0);

			df_mtx_row_add(A, j, i, s);
			df_mtx_row_add(B, j, i, s);
		}
	}



	for (size_t i = edge_size - 1; i > 0; i--)
	{
		r0 = df_mtx_get(A, i, i);

		for (size_t j = 0; j < i; j++)
		{
			rx = df_mtx_get(A, j, i);
			s = -(rx/r0);

			df_mtx_row_add(A, j, i, s);
			df_mtx_row_add(B, j, i, s);
		}
	}

	/* Now that the bottom triangle is all zeroes,
	 * the diagonal is scaled to make it all 1 */
	for (size_t i = 0; i < edge_size; i++)
	{
		s = 1.0 / df_mtx_get(A, i, i);
		df_mtx_row_scale(A, i, s);
		df_mtx_row_scale(B, i, s);
	}

	return 0;

}
