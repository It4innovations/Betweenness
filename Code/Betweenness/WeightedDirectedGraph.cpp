#include "WeightedDirectedGraph.h"

WeightedDirectedGraph::WeightedDirectedGraph(int vertices, std::vector<Edge> edges): edges(std::move(edges))
{
	this->vertices = vertices;
	adj = new vector<Edge>[vertices];	//array of vectors of adj vertices to vertex represented by index
	alpha = new btw_num_t[vertices];
	beta = new btw_num_t[vertices];

	for (size_t i = 0; i < vertices; i++)
	{
		alpha[i] = 1;
		beta[i] = 1;
	}
}

int WeightedDirectedGraph::GetVertices() const
{
	return vertices;
}

Edge * WeightedDirectedGraph::GetEdge(int id)
{
    return &edges[id];
}

int WeightedDirectedGraph::GetEdges() const
{
	return static_cast<int>(this->edges.size());
}

void WeightedDirectedGraph::AddEdge(Edge & edge)
{
	adj[edge.GetInput()].push_back(edge);//insert edge to adjacency "list" (uses vectors)
}

void WeightedDirectedGraph::AddEdge(int id, int input, int output, btw_num_t length)
{
	Edge edge(id, input, output, length);
	AddEdge(edge);
}

vector<Edge> & WeightedDirectedGraph::GetAdjacentVertices(int vertex)
{
	return adj[vertex];
}

btw_num_t WeightedDirectedGraph::NormalizeWeights()
{
	btw_num_t maxWeight = 0;
	for (size_t i = 0; i < vertices; i++)
	{
		for (auto &adjEdge : adj[i])
		{
			if (adjEdge.GetWeight() > maxWeight)
			{
				maxWeight = adjEdge.GetWeight();
			}
		}
	}

	for (size_t i = 0; i < vertices; i++)
	{
		for (auto &adjEdge : adj[i])
		{
			adjEdge.SetWeight(adjEdge.GetWeight() / maxWeight);
		}
	}

	return maxWeight;
}

void WeightedDirectedGraph::DenormalizeWeights(btw_num_t denormalizeValue)
{
	btw_num_t maxWeight = denormalizeValue;

	for (size_t i = 0; i < vertices; i++)
	{
		for (auto &adjEdge : adj[i])
		{
			adjEdge.SetWeight(adjEdge.GetWeight() * maxWeight);
		}
	}
}

btw_num_t * WeightedDirectedGraph::GetAlpha()
{
	return alpha;
}

btw_num_t * WeightedDirectedGraph::GetBeta()
{
	return beta;
}

WeightedDirectedGraph::~WeightedDirectedGraph()
{	
	delete[] adj;	//delete array of vectors
	delete[] alpha;
	delete[] beta;

	edges.clear();
}