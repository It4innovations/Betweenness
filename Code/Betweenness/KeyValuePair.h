#pragma once

#include <cstdint>
#include "Types.h"

class KeyValuePair
{
public:
	btw_num_t Key;
	int64_t Value;

	KeyValuePair(btw_num_t key, int64_t value);
	friend bool operator>(const KeyValuePair & lhs, const KeyValuePair & rhs);
	~KeyValuePair();
};
