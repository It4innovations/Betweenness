#pragma once
#include "Types.h"
#include <cmath>
#include <stdlib.h>

class Utils
{
public:
	Utils();
	static bool AreEqual(btw_num_t a, btw_num_t b)
	{
		btw_num_t EPSILON = 0.000001;
		return std::fabs(a - b) < EPSILON;
	}
	static btw_num_t RandBetween(btw_num_t minIncluseive, btw_num_t maxInclusive);
	static btw_num_t* AllocateArray(int rows, btw_num_t defaultValue);
	static btw_num_t** AllocateMatrix(int rows, int columns, btw_num_t defaultValue);
	static void DeallocateMatrix(btw_num_t** matrix, int rows);
	~Utils();
};
