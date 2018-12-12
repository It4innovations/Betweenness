#include "WeightedDirectedGraph.h"

WeightedDirectedGraph::WeightedDirectedGraph(int vertices, std::vector<Edge> edges): edges(std::move(edges))
{
	this->vertices = vertices;
	adj = new vector<Edge>[vertices];	//array of vectors of adj vertices to vertex represented by index
	alphas = new btw_num_t*[vertices];	//matrix of alphas
	betas = new btw_num_t*[vertices];	//matrix of betas

	for (size_t i = 0; i < vertices; i++)
	{
		alphas[i] = new btw_num_t[vertices];
		betas[i] = new btw_num_t[vertices];
		for (size_t j = 0; j < vertices; j++)
		{
			alphas[i][j] = 1;
			betas[i][j] = 1;
		}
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

btw_num_t ** WeightedDirectedGraph::GetAlphas()
{
	return alphas;
}

btw_num_t ** WeightedDirectedGraph::GetBetas()
{
	return betas;
}

void WeightedDirectedGraph::SetAlphas(btw_num_t ** alphas)
{
	for (size_t i = 0; i < vertices; i++)
	{
		for (size_t j = 0; j < vertices; j++)
		{
			this->alphas[i][j] = alphas[i][j];
		}
	}
}

void WeightedDirectedGraph::SetBetas(btw_num_t ** betas)
{
	for (size_t i = 0; i < vertices; i++)
	{
		for (size_t j = 0; j < vertices; j++)
		{
			this->betas[i][j] = betas[i][j];
		}
	}
}

void WeightedDirectedGraph::SetAlphasAndBetas(btw_num_t ** alphas, btw_num_t ** betas)
{
	for (size_t i = 0; i < vertices; i++)
	{
		for (size_t j = 0; j < vertices; j++)
		{
			this->alphas[i][j] = alphas[i][j];
			this->betas[i][j] = betas[i][j];
		}
	}
}

WeightedDirectedGraph::~WeightedDirectedGraph()
{	
	delete[] adj;	//delete array of vectors

	for (size_t i = 0; i < vertices; i++)
	{
		delete[] alphas[i];
		delete[] betas[i];
	}
	delete[] alphas;
	delete[] betas;

	edges.clear();
}