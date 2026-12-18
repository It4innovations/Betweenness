#pragma once

#include <cstdint>
#include "Types.h"

class KeyValuePair
{
public:
	int64_t Key;
	int64_t Value;

	KeyValuePair(int64_t key, int64_t value);
	friend bool operator>(const KeyValuePair & lhs, const KeyValuePair & rhs);
	~KeyValuePair();
};
