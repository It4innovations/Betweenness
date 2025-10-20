#pragma once
#include "Types.h"
#include <iostream>

using namespace std;

class Edge
{
private:
	int64_t input;
	int64_t output;
	btw_num_t length;
	int64_t id;
public:
	int64_t GetInput() { return input; }
	int64_t GetOutput() { return output; }
	void SetInput(int64_t input);
	void SetOutput(int64_t output);
	btw_num_t GetWeight() { return length; }
	void SetWeight(btw_num_t weight) { this->length = weight; }
	int64_t GetId() { return id; }

	Edge(int64_t id, int64_t input, int64_t output, btw_num_t length);
	~Edge();
};
