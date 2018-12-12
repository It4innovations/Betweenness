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
	//Later use some better function
	struct PairHash {
	public:
		template <typename T, typename U>
		std::size_t operator()(const std::pair<T, U> &x) const
		{
			return std::hash<T>()(x.first) ^ std::hash<U>()(x.second);
		}
	};

	vector<Edge> *adj;
	std::vector<Edge> edges;

	int vertices;

	btw_num_t **alphas;
	btw_num_t **betas;

	void AddEdge(Edge & edge);
public:
	WeightedDirectedGraph(int vertices, std::vector<Edge> edges);

	int GetVertices() const;
	Edge * GetEdge(int id);
	int GetEdges() const;
	
	void AddEdge(int id, int input, int output, btw_num_t length);

	//Returns list of edges for a given vertex
	vector<Edge> & GetAdjacentVertices(int vertex);

	//Normalizes weights of edges in graph to <0,1> and returns denormalizeValue
	btw_num_t NormalizeWeights();
	void DenormalizeWeights(btw_num_t denormalizeValue);
	

	btw_num_t ** GetAlphas();//Source vertex importance
	btw_num_t ** GetBetas();//Destination vertex importance
	
	void SetAlphas(btw_num_t ** alphas);
	void SetBetas(btw_num_t ** betas);
	void SetAlphasAndBetas(btw_num_t ** alphas, btw_num_t ** betas);

	~WeightedDirectedGraph();
};
