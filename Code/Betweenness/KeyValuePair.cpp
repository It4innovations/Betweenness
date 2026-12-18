#include "KeyValuePair.h"

KeyValuePair::KeyValuePair(int64_t key, int64_t value)
{
	this->Key = key;
	this->Value = value;
}

bool operator>(const KeyValuePair & lhs, const KeyValuePair & rhs)
{
	return lhs.Key > rhs.Key;
}

KeyValuePair::~KeyValuePair()
{
}