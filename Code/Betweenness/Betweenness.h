#pragma once
#include "KeyValuePair.h"
#include "WeightedDirectedGraph.h"
#include "Utils.h"
#include "Types.h"
#include <stdlib.h>
#include <queue>
#include <stack>
#include <list>
#include <iostream>
#include <omp.h>
#include <chrono>
#include <cfloat>
#include <cmath>
#include <mpi.h>
#include <functional> //greater
#include <unordered_set>
#include "BetweennessResult.h"

//Betweenness algorithm calculates betweenness values for vertices and also edges
class Betweenness
{
private:
	WeightedDirectedGraph *graph;
	int64_t *GetRangesOfWork(int64_t count, int64_t n);
public:
	Betweenness(WeightedDirectedGraph &graph);
	//Serial version of betweenness
	BetweennessResult Calculate(int64_t startVertex, int64_t endVertex);
	//OpenMP version of betweenness
	BetweennessResult CalculateOpenMP(int64_t startVertex, int64_t endVertex, int64_t threads);
	//btw_num_t* CalculateOpenMP2(int64_t startVertex, int64_t endVertex, int64_t threads);
	BetweennessResult CalculateMpi(int64_t startVertex, int64_t endVertex, int64_t threads, int64_t chunkSize);
	~Betweenness();
};
