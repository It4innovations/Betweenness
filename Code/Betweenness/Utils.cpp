#include "Utils.h"

Utils::Utils()
{
}

btw_num_t Utils::RandBetween(btw_num_t minIncluseive, btw_num_t maxInclusive) {
	btw_num_t val = rand() / RAND_MAX;
	btw_num_t range = maxInclusive - minIncluseive;	//with +1 to max => exclusive, but take care of overflow
	return (val * range) + minIncluseive;
}

btw_num_t * Utils::AllocateArray(int rows, btw_num_t defaultValue)
{
	btw_num_t *items = new btw_num_t[rows];
	for (size_t i = 0; i < rows; i++)
	{
		items[i] = defaultValue;
	}
	return items;
}

btw_num_t ** Utils::AllocateMatrix(int rows, int columns, btw_num_t defaultValue)
{
	btw_num_t **matrix = new btw_num_t*[rows];
	for (size_t i = 0; i < rows; i++)
	{
		matrix[i] = new btw_num_t[columns];
		for (size_t j = 0; j < columns; j++)
		{
			matrix[i][j] = defaultValue;
		}
	}
	return matrix;
}

void Utils::DeallocateMatrix(btw_num_t ** matrix, int rows)
{
	for (size_t i = 0; i < rows; i++)
	{
		delete[] matrix[i];
	}
	delete[] matrix;
}

Utils::~Utils()
{
}
