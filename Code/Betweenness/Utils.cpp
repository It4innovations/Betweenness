#include "Utils.h"

Utils::Utils()
{
}



btw_num_t Utils::RandBetween(btw_num_t minIncluseive, btw_num_t maxInclusive) {
	btw_num_t val = rand() / RAND_MAX;
	btw_num_t range = maxInclusive - minIncluseive;	//with +1 to max => exclusive, but take care of overflow
	return (val * range) + minIncluseive;
}

btw_num_t ** Utils::AllocateMatrix(int64_t rows, int64_t columns, btw_num_t defaultValue)
{
	btw_num_t **matrix = new btw_num_t*[rows];
	for (int64_t i = 0; i < rows; i++)
	{
		matrix[i] = new btw_num_t[columns];
		for (int64_t j = 0; j < columns; j++)
		{
			matrix[i][j] = defaultValue;
		}
	}
	return matrix;
}

void Utils::DeallocateMatrix(btw_num_t ** matrix, int64_t rows)
{
	if (matrix == nullptr)
	{
		return;
	}
	for (int64_t i = 0; i < rows; i++)
	{
		delete[] matrix[i];
	}
	delete[] matrix;
}

Utils::~Utils()
{
}
