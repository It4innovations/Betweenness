#include <time.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <queue>
#include "KeyValuePair.h"
#include "WeightedDirectedGraph.h"
#include "Betweenness.h"
#include "Types.h"
#include <chrono>
#include <cfloat>
#include <cstring>
#include <mpi.h>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <string>

void PrintUsage();
void WriteResult(btw_num_t * bw, btw_num_t * ebw, WeightedDirectedGraph * graph, string filename, std::vector<int64_t> * verticesNewToOld, std::vector<int64_t> * edgesNewToOld);
WeightedDirectedGraph * ReadGraph(string fileName, string alphaFileName, string betaFileName, std::vector<int64_t> * verticesNewToOld, std::vector<int64_t> * edgesNewToOld);
btw_num_t ** ReadImportance(string fileName, int64_t vertices, std::map<int64_t, int64_t> * vertexOldToNewMap, btw_num_t * importance);
void PrintParameters(int64_t version, string file, int64_t startVertex, int64_t endVertex, int64_t chunkSize, int64_t threads, int64_t processes, string alphaFile, string betaFile);

int main(int argc, char* argv[])
{
	MPI_Init(&argc, &argv);

	string file = "graph.csv";
	string alphaFile = "";
	string betaFile = "";
	std::string outputFile = "out";
	int64_t threads = 1;	//omp_get_max_threads();
	int64_t version = 0;	//0=serial, 1=openmp, other=mpi
	int64_t chunkSize = 100;
	int64_t startVertex = 0;
	int64_t endVertex = 0;

	for (size_t i = 1; i < argc; i++)
	{
		string argument = string(argv[i]);
		if (argument == "-h" || argument == "-help" || argument == "--help")
		{
			PrintUsage();
			exit(0);
		}
		else
		{
			if (i + 1 == argc)
			{
				PrintUsage();
				exit(0);
			}

			if (argument == "-v")		// Version
			{
				version = atoi(argv[i + 1]);
			}
			else if (argument == "-f")	// File path with graph
			{
				file = argv[i + 1];
			}
			else if (argument == "-s")	// Start vertex
			{
				startVertex = atoi(argv[i + 1]);
			}
			else if (argument == "-e")	// End vertex
			{
				endVertex = atoi(argv[i + 1]);
			}
			else if (argument == "-ch")	// Chunk size
			{
				chunkSize = atoi(argv[i + 1]);
			}
			else if (argument == "-t")	// Number of used threads
			{
				threads = atoi(argv[i + 1]);
			}
			else if (argument == "-a")	// File with alpha values
			{
				alphaFile = argv[i + 1];
			}
			else if (argument == "-b")	// File with beta values
			{
				betaFile = argv[i + 1];
			}
            else if (argument == "-o")	// Serialized output
            {
                outputFile = argv[i + 1];
			}
			i++;
		}
	}

	int rank;
	int size;
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	MPI_Comm_size(MPI_COMM_WORLD, &size);

	std::vector<int64_t> * verticesNewToOld = new std::vector<int64_t>();
	std::vector<int64_t> * edgesNewToOld = new std::vector<int64_t>();

	WeightedDirectedGraph *graph = ReadGraph(file, alphaFile, betaFile, verticesNewToOld, edgesNewToOld);//if alpha and beta string is "" then default alpha and beta values are used (1, 1, ...)
	graph->NormalizeWeights();


	if (startVertex < 0 || startVertex > graph->GetVertices())
	{
		startVertex = 0;
	}

	if (endVertex <= 0 || endVertex > graph->GetVertices())
	{
		endVertex = graph->GetVertices();
	}

	Betweenness *bb = new Betweenness(*graph);
	auto start_time = chrono::high_resolution_clock::now();

	BetweennessResult result;
	if(rank == 0) PrintParameters(version, file, startVertex, endVertex, chunkSize, threads, size, alphaFile, betaFile);

	if (version == 0)
	{
		cout << "Betweenness started " << endl;
		result = bb->Calculate(startVertex, endVertex);
	}
	else if (version == 1)
	{
		cout << "Betweenness started " << endl;
		result = bb->CalculateOpenMP(startVertex, endVertex, threads);
	}
	else
	{
		if (rank == 0) cout << "Betweenness started " << endl;
		result = bb->CalculateMpi(startVertex, endVertex, threads, chunkSize);
	}

	if (version == 0
		|| version == 1
		|| rank == 0)
	{
		auto end_time = chrono::high_resolution_clock::now();
		auto time = end_time - start_time;
		cout << "Input graph contained: " << graph->GetVertices() << " vertices and " << graph->GetEdges() << " edges." << endl;
		cout << "Betweenness took " <<
			chrono::duration_cast<chrono::milliseconds>(time).count() << " ms to run.\n";
	}

	if (rank == 0)
	{
		btw_num_t *betweenness = result.VertexBetweenness;
		btw_num_t *edgeBetweenness = result.EdgeBetweenness;
		WriteResult(betweenness, edgeBetweenness, graph, outputFile, verticesNewToOld, edgesNewToOld);

		delete[] betweenness;
		delete[] edgeBetweenness;
	}

	delete verticesNewToOld;
	delete edgesNewToOld;

	delete graph;
	delete bb;

	MPI_Finalize();
	return 0;
}

void PrintParameters(int64_t version, string file, int64_t startVertex, int64_t endVertex, int64_t chunkSize, int64_t threads, int64_t processes, string alphaFile, string betaFile)
{
	cout << "Betweenness parameters:" << endl;
	cout << "-version: " << version << endl;
	cout << "-file: " << file << endl;
	cout << "-startVertex: " << startVertex << endl;
	cout << "-endVertex: " << endVertex << endl;
	if(version == 1 || version == 2) cout << "-threads: " << threads << endl;
	if(version == 2) cout << "-chunkSize: " << chunkSize << endl << "-processes: " << processes << endl;
	cout << "-alphaFile: " << alphaFile << endl;
	cout << "-betaFile: " << betaFile << endl;
	cout << endl;

	std::cout << "Floating point: ";
	#ifdef NUM_SINGLE
		std::cout << "SINGLE" << std::endl;
	#elif NUM_DOUBLE
		std::cout << "DOUBLE" << std::endl;
	#endif

		std::cout << "Vertex importance: ";
	#ifdef BTW_USE_EXTENSION
		std::cout << "YES" << std::endl;
   	#else
		std::cout << "NO" << std::endl;
	#endif
}

void PrintUsage()
{
	cout << endl;
	cout << "Help for betweenness algorithm parameters" << endl;
	cout << "Usage: ./betweenness.exe -f <file> -v <version> -w <weight> -s <start> -e <end> -ch <chunk> -t <threads> -a <alphas> -b <betas>" << endl;
	cout << "Usage: mpirun -n 24 ./betweenness.exe -f <file> -v <version> -w <weight> -s <start> -e <end> -ch <chunk> -t <threads> -a <alphas> -b <betas>" << endl;

	cout << "Where:" << endl;
	cout << " <file>: \tFile with graph in .csv format" << endl;
	cout << " <version>: \t0 is serial[default], 1 is OpenMP version, 2 is MPI" << endl;
	cout << " <start>: \tFrom which vertex id calculate betweenness [default=0]" << endl;
	cout << " <end>: \tTo which vertex id calculate [default=last vertex of graph]" << endl;
	cout << " <chunk>: \tSize of work for mpi slave processes (number of vertices)" << endl;
	cout << " <threads>: \tUsed threads by parallel version or each slave process" << endl;
	cout << " <alphas>: \tFile with alpha values for node importance" << endl;
	cout << " <betas>: \tFile with beta values for node importance" << endl;
	cout << endl;

}

void WriteResult(btw_num_t * bw, btw_num_t * ebw, WeightedDirectedGraph * graph, string filename, std::vector<int64_t> * verticesNewToOld, std::vector<int64_t> * edgesNewToOld)
{
	ofstream file(filename + "-edge.csv");

	file << "ID;VALUE" << endl;
	file.setf(ios::fixed);
	file.precision(4);

	for (size_t i = 0; i < graph->GetEdges(); i++)
	{
        int64_t id = (*(edgesNewToOld))[i];
		file << id << ";" << ebw[i] << '\n';
	}

	file.close();

	ofstream file2(filename + "-vertex.csv");
	file2 << "ID;VALUE" << endl;
	file2.setf(ios::fixed);
	file2.precision(4);

	for (size_t i = 0; i < graph->GetVertices(); i++)
	{
        int64_t id = (*(verticesNewToOld))[i];
		file2 << id << ";" << bw[i] << '\n';
	}

	file2.close();
}

WeightedDirectedGraph * ReadGraph(string fileName, string alphaFileName, string betaFileName, std::vector<int64_t> * verticesNewToOld, std::vector<int64_t> * edgesNewToOld)
{
	int rank;
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	//first line is head id1;id2;dist;edge_id
	//other lines are edges 35373027;35405905;101;42060111

	//Load graph
	CsvReader reader(';');
	ifstream inputFileStream(fileName);//open the file
	string line;
	getline(inputFileStream, line);//read first line, which is head

	std::map<int64_t, int64_t> *vertexOldToNewMap = new std::map<int64_t, int64_t>();
	std::vector<Edge> edges;

	int64_t edgeCounter = 0;
	int64_t v;
    int64_t w;
	int64_t weight;
	int64_t edgeId;
	while (getline(inputFileStream, line))
	{
		istringstream iss(line);
		iss >> reader;

		try
		{
			v = stoll(reader[0]);
			w = stoll(reader[1]);
			weight = stod(reader[2]);
			edgeId = stoll(reader[3]);
		}
		catch (const std::exception& e)
		{
			std::cout << "Error in Graph file at line: " << line << std::endl;
		}

        int64_t newV, newW;

		//Insert first edge
		int64_t count = vertexOldToNewMap->size();
		if (vertexOldToNewMap->count(v))//if map contains key return its value
		{
			newV = (*vertexOldToNewMap)[v];
		}
		else//put the key to map and return its value = count
		{
			(*vertexOldToNewMap).insert(std::pair<int64_t, int64_t>(v, count));
			newV = count;
			if (rank == 0) { verticesNewToOld->push_back(v); }
		}

		//Insert second edge
		count = vertexOldToNewMap->size();
		if (vertexOldToNewMap->count(w))//if map contains key return its value
		{
			newW = (*vertexOldToNewMap)[w];
		}
		else//put the key to map and return its value = count
		{
			(*vertexOldToNewMap).insert(std::pair<int64_t, int64_t>(w, count));
			newW = count;
			if (rank == 0) { verticesNewToOld->push_back(w); }
		}


		if (rank == 0) { edgesNewToOld->push_back(edgeId); }

		edges.push_back(Edge(edgeCounter, newV, newW, weight));
		edgeCounter++;
	}
	inputFileStream.close();


	int64_t vertices = vertexOldToNewMap->size();
	WeightedDirectedGraph *graph = new WeightedDirectedGraph(vertices, edges);
	
	for (size_t i = 0; i < edges.size(); i++)
	{
		graph->AddEdge(edges[i].GetId(), edges[i].GetInput(), edges[i].GetOutput(), edges[i].GetWeight());//remaping indexes of edges
	}

	//SET VERTEX IMPORTANCE
	graph->SetAlphas(ReadImportance(alphaFileName, vertices, vertexOldToNewMap, graph->GetAlpha()));
	graph->SetBetas(ReadImportance(betaFileName, vertices, vertexOldToNewMap, graph->GetBeta()));

	delete vertexOldToNewMap;

	return graph;
}

btw_num_t ** ReadImportance(string fileName, int64_t vertices, std::map<int64_t, int64_t> * vertexOldToNewMap, btw_num_t * importance)
{
	if (fileName == "")
	{
		return nullptr;
	}

	CsvReader reader(';');

	ifstream file(fileName);
	string line;
	getline(file, line);	// First line is header

	std::vector<int64_t> keys;
	size_t columns = 0;
	while (getline(file, line))
	{
		istringstream stream(line);
		stream >> reader;

		int64_t key = stoll(reader[0]);
		keys.push_back(key);
		columns = std::max(columns, reader.size());

		if (reader.size() == 2)
		{
			int64_t newId = (*vertexOldToNewMap)[key];
			importance[newId] = stod(reader[1]);
		}
	}

	if (columns <= 2)
	{
		return nullptr;
	}

	std::vector<int64_t> newIds;
	std::set<int64_t> uniqueIds;
	for (int64_t key : keys)
	{
		auto vertex = vertexOldToNewMap->find(key);
		if (vertex != vertexOldToNewMap->end())
		{
			newIds.push_back(vertex->second);
			uniqueIds.insert(vertex->second);
		}
	}

	if (keys.size() != vertices || uniqueIds.size() != vertices)
	{
		cerr << "Importance matrix " << fileName << " must contain every graph vertex exactly once" << endl;
		MPI_Abort(MPI_COMM_WORLD, 1);
	}

	btw_num_t **matrix = Utils::AllocateMatrix(vertices, vertices, 1);

	file.clear();
	file.seekg(0);
	getline(file, line);
	for (int64_t i = 0; i < vertices; i++)
	{
		getline(file, line);
		istringstream stream(line);
		stream >> reader;

		if (reader.size() != vertices + 1)
		{
			cerr << "Importance matrix " << fileName << " must have " << vertices + 1 << " columns at line " << i + 2 << endl;
			MPI_Abort(MPI_COMM_WORLD, 1);
		}

		for (int64_t j = 0; j < vertices; j++)
		{
			matrix[newIds[i]][newIds[j]] = stod(reader[j + 1]);
		}
	}

	return matrix;
}
