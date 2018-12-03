#pragma once
#include "Types.h"
#include <iostream>

using namespace std;

class Edge
{
private:
	btw_num_t length;
	int input;
	int output;
	int id;
public:
	int GetInput() { return input; }
	int GetOutput() { return output; }
	void SetInput(int input);
	void SetOutput(int output);
	btw_num_t GetWeight() { return length; }
	void SetWeight(btw_num_t weight) { this->length = weight; }
	int GetId() { return id; }

	Edge(int id, int input, int output, btw_num_t length);
	~Edge();
};
