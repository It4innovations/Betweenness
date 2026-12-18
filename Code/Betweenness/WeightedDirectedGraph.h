#pragma once
#include "Types.h"
#include <list>
#include <stdlib.h>
#include "Edge.h"
#include <set>
#include <unordered_map>
#include <map>
#include <queue>
#include <stack>
#include <cfloat>
#include <cstring>
#include <functional>

#include <fstream>
#include <iostream>
#include <sstream>

#include "CsvReader.h"

class WeightedDirectedGraph
{
private:
	vector<size_t> regions;
	vector<unordered_map<size_t, btw_num_t>> regionWeights;

	vector<Edge> *adj;
	std::vector<Edge> edges;

	int64_t vertices;

	btw_num_t *alpha;
	btw_num_t *beta;
	btw_num_t **alphas = nullptr;
	btw_num_t **betas = nullptr;

	void AddEdge(Edge & edge);
public:
	WeightedDirectedGraph(int64_t vertices, std::vector<Edge> edges);

	int64_t GetVertices() const;
	Edge * GetEdge(int64_t id);
	int64_t GetEdges() const;
	
	void AddEdge(int64_t id, int64_t input, int64_t output, int64_t length);

	//Returns list of edges for a given vertex
	vector<Edge> & GetAdjacentVertices(int64_t vertex);

	void SetRegions(vector<size_t> ids, vector<unordered_map<size_t, btw_num_t>> weights);
	btw_num_t GetPairWeight(int64_t source, int64_t target) const;
	

	btw_num_t * GetAlpha();//Source vertex importance
	btw_num_t * GetBeta();//Destination vertex importance

	btw_num_t ** GetAlphas();
	btw_num_t ** GetBetas();
	void SetAlphas(btw_num_t ** alphas);
	void SetBetas(btw_num_t ** betas);
	
	~WeightedDirectedGraph();
};
