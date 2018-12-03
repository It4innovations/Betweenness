#include "Utils.h"

Utils::Utils()
{
}



btw_num_t Utils::RandBetween(btw_num_t minIncluseive, btw_num_t maxInclusive) {
	btw_num_t val = rand() / RAND_MAX;
	btw_num_t range = maxInclusive - minIncluseive;	//with +1 to max => exclusive, but take care of overflow
	return (val * range) + minIncluseive;
}

Utils::~Utils()
{
}
