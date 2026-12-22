#include <stddef.h> // size_t, NULL
#include <stdint.h> // SIZE_MAX
#include <stdlib.h> // calloc

#include <assert.h>

// start at (0,0)
#define mtx_pos(mtx,row,col) ((mtx)->data[(row) * (mtx)->cols + (col)])


struct df_matrix
{
	double *data;
	size_t rows;
	size_t cols;
};

struct df_matrix* df_mtx_alloc(size_t in_rows, size_t in_cols)
{
	if (in_rows == 0 || in_cols == 0 || in_rows > SIZE_MAX / in_cols)
		return NULL;

	struct df_matrix *new_matrix = malloc(sizeof(struct df_matrix));

	if (!new_matrix)
		return NULL;



	new_matrix->data = calloc(in_rows * in_cols, sizeof(double));

	if (!new_matrix->data)
	{
		free(new_matrix);
		return NULL;
	}

	new_matrix->rows = in_rows;
	new_matrix->cols = in_cols;

	return new_matrix;
}


void df_mtx_free(struct df_matrix ** mtx)
{
	if (!mtx || !*mtx)
		return;

	free((*mtx)->data);
	free(*mtx);
	*mtx = NULL;
}

size_t df_mtx_rows(struct df_matrix *mtx)
{
	assert(mtx);
	return mtx->rows;
}

size_t df_mtx_columns(struct df_matrix *mtx)
{
	assert(mtx);
	return mtx->cols;
}

int df_mtx_square(struct df_matrix *mtx)
{
	assert(mtx);
	return (mtx->rows == mtx->cols);
}

void df_mtx_set(struct df_matrix *mtx, size_t row, size_t col, double val)
{
	assert(mtx && row < mtx->rows && col < mtx->cols);
	mtx_pos(mtx,row,col) = val;
}


double df_mtx_get(const struct df_matrix *mtx, size_t row, size_t col)
{
	assert(mtx && row < mtx->rows && col < mtx->cols);
	return mtx_pos(mtx,row,col);
}

struct df_matrix* df_mtx_add(const struct df_matrix *mtx1, const struct df_matrix *mtx2)
{
	assert(mtx1 && mtx2 && mtx1->rows == mtx2->rows && mtx1->cols == mtx2->cols);

	struct df_matrix *mtx3 = df_mtx_alloc(mtx1->rows, mtx1->cols);

	if (!mtx3)
		return NULL;


	for (size_t i = 0; i < mtx1->rows * mtx1->cols; i++)
		mtx3->data[i] = mtx1->data[i] + mtx2->data[i];

	return mtx3;
}

struct df_matrix* df_mtx_subtract(const struct df_matrix *mtx1, const struct df_matrix *mtx2)
{
	assert(mtx1 && mtx2 && mtx1->rows == mtx2->rows && mtx1->cols == mtx2->cols);

	struct df_matrix *mtx3 = df_mtx_alloc(mtx1->rows, mtx1->cols);

	if (!mtx3)
		return NULL;


	for (size_t i = 0; i < mtx1->rows * mtx1->cols; i++)
		mtx3->data[i] = mtx1->data[i] - mtx2->data[i];

	return mtx3;
}

/* Constant - Matrix Multiplication */
struct df_matrix* df_mtx_const_multiply(const struct df_matrix *mtx, const double c)
{
	assert(mtx);

	struct df_matrix *mtx2 = df_mtx_alloc(mtx->rows, mtx->cols);

	if (!mtx2)
		return NULL;

	for (size_t i = 0; i<mtx->rows*mtx->cols; i++)
		mtx2->data[i] = mtx->data[i] * c;

	return mtx2;
}

/* Matix - Matrix Multiplication */
struct df_matrix* df_mtx_multiply(const struct df_matrix *mtx1, const struct df_matrix *mtx2)
{
	assert(mtx1 && mtx2 && mtx2->rows == mtx1->cols);

	struct df_matrix *mtx3 = df_mtx_alloc(mtx1->rows, mtx2->cols);

	if (!mtx3)
		return NULL;


	for (size_t r = 0; r < mtx3->rows; r++)
		for (size_t c = 0; c < mtx3->cols; c++)
			for (size_t i = 0; i < mtx1->cols; i++)
				mtx_pos(mtx3,r,c) += mtx_pos(mtx1,r,i) * mtx_pos(mtx2,i,c);


	return mtx3;
}

struct df_matrix* df_mtx_transpose(const struct df_matrix *mtx)
{
	assert(mtx);

	struct df_matrix *mtx2 = df_mtx_alloc(mtx->cols, mtx->rows);

	if (!mtx2)
		return NULL;

	//Transpose loop
	for (size_t r = 0; r < mtx2->rows; r++)
		for (size_t c = 0; c < mtx2->cols; c++)
			mtx_pos(mtx2, r, c) = mtx_pos(mtx, c, r);

	return mtx2;
}

int df_mtx_row_swap(const struct df_matrix* mtx, const size_t r1, const size_t r2)
{
	/* Check that mtx is allocated and that r1 and r2 are within bounds.*/
	if (!mtx  || r1 >= mtx->rows || r2 >= mtx->rows)
		return 0;

	register double temp;

	for (size_t i = 0; i < mtx->cols; i++)
	{
		temp = mtx_pos(mtx,r1,i);
		mtx_pos(mtx,r1,i) = mtx_pos(mtx,r2,i);
		mtx_pos(mtx,r2,i) = temp;
	}


	return 1;

}

int df_mtx_row_scale(struct df_matrix* mtx, const size_t r, const double s)
{
	// Check that mtx is allocated and r is within limits.
	if (!mtx || r >= mtx->rows)
		return 0;

	// Iterate through the row and multiply.
	for (size_t i = 0; i < mtx->cols; i++)
		mtx_pos(mtx,r,i) = mtx_pos(mtx,r,i)*s;

	return 1;
}

int df_mtx_row_add(struct df_matrix* mtx, const size_t r1, const size_t r2, const double s)
{
	// Check that mtx is allocated and r1, r2 are within bounds.
	if (!mtx || r1 >= mtx->rows || r2 >= mtx->rows)
		return 0;

	// r1 = r1 + r2 * s
	for (size_t i = 0; i < mtx->cols; i++)
		mtx_pos(mtx,r1,i) = mtx_pos(mtx,r1,i) + mtx_pos(mtx,r2,i) * s;

	return 1;
}















