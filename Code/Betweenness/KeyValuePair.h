#pragma once
#include "Types.h"

class KeyValuePair
{
public:
	btw_num_t Key;
	int Value;

	KeyValuePair(btw_num_t key, int value)
	{
		this->Key = key;
		this->Value = value;
	}

	friend bool operator>(const KeyValuePair & lhs, const KeyValuePair & rhs)
	{
		return lhs.Key > rhs.Key;
	}
};
