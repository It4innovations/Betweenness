#include "Edge.h"

void Edge::SetInput(int input)
{
	this->input = input;
}

void Edge::SetOutput(int output)
{
	this->output = output;
}


Edge::Edge(int id, int input, int output, btw_num_t length)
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
