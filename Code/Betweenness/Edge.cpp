#include "Edge.h"

void Edge::SetInput(int64_t input)
{
	this->input = input;
}

void Edge::SetOutput(int64_t output)
{
	this->output = output;
}


Edge::Edge(int64_t id, int64_t input, int64_t output, btw_num_t length)
{
	this->id = id;
	this->input = input;
	this->output = output;
	this->length = length;
}



Edge::~Edge()
{
	//cout << "Edge " << input << ", " << output << ", " << weight << " destroyed\n";
}
