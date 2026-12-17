#include "Betweenness.h"


int64_t * Betweenness::GetRangesOfWork(int64_t count, int64_t n)
{
	//first use rangesOfWork array to get counts of work for count=6 and n=4 => [2,2,1,1]
	int64_t *rangesOfWork = new int64_t[n + 1];
	int64_t minWork = count / n;
	for (size_t i = 1; i < n + 1; i++)
	{
		rangesOfWork[i] = minWork;
	}

	int64_t remaining = count - n * minWork;
	for (size_t i = 1; i < remaining + 1; i++)
	{
		rangesOfWork[i] += 1;
	}

	rangesOfWork[0] = 0;	//transform array of counts to ranges of work [0,2,4,5,6]
	for (size_t i = 1; i < n + 1; i++)
	{
		rangesOfWork[i] += rangesOfWork[i - 1];
	}
	
	return rangesOfWork;
}

Betweenness::Betweenness(WeightedDirectedGraph &graph)
{
	this->graph = &graph;
}

BetweennessResult Betweenness::Calculate(int64_t startVertex, int64_t endVertex)
{
	int64_t vertices = graph->GetVertices();
	int64_t edges = graph->GetEdges();
	btw_num_t *betweenness = new btw_num_t[vertices];
	btw_num_t *edgeBetweenness = new btw_num_t[edges];
	for (size_t i = 0; i < vertices; i++)
	{
		betweenness[i] = 0;
	}
	for (size_t i = 0; i < edges; i++)
	{
		edgeBetweenness[i] = 0;
	}

	priority_queue<KeyValuePair, vector<KeyValuePair>, greater<KeyValuePair>> Q;
	stack<int64_t> S;
	btw_num_t *dist = new btw_num_t[vertices];
	vector<int64_t> *Pred;	//list of predecessors is faster
	btw_num_t *sp = new btw_num_t[vertices];
	btw_num_t *delta = new btw_num_t[vertices];
	bool *isInStack = new bool[vertices];
	Pred = new vector<int64_t>[vertices];
	btw_num_t * alpha = graph->GetAlpha(); //extention about vertex importance
	btw_num_t * beta = graph->GetBeta();
	btw_num_t ** alphas = graph->GetAlphas();
	btw_num_t ** betas = graph->GetBetas();
	
	for (int64_t s = startVertex; s < endVertex; s++)
	{
		//Single source shortest-paths problem
		{
			//Initialization
			{
				for (int64_t i = 0; i < vertices; i++)
				{
					Pred[i].clear();
					dist[i] = std::numeric_limits<btw_num_t>::max();
					sp[i] = 0;
					isInStack[i] = false;
				}
				dist[s] = 0;
				sp[s] = 1;
				Q.emplace(dist[s], s);
			}

			while (!Q.empty())
			{
				KeyValuePair pair = Q.top();
				int64_t v = pair.Value;
				Q.pop();
				btw_num_t distance = dist[v];

				//this part of code should replace updating in priority queue which is expensive?
				if (isInStack[v] == false)
				{
					isInStack[v] = true;
					S.push(v);

					vector<Edge>& adjEdges = graph->GetAdjacentVertices(v);	//vector of edges is faster than list
					for (auto &adjEdge : adjEdges)
					{
						btw_num_t edgeDistance = adjEdge.GetWeight();

						int64_t w = adjEdge.GetOutput();

						//path discovery, shorter path found?
						if (dist[w] > distance + edgeDistance)
						{
							dist[w] = distance + edgeDistance;
							Q.emplace(dist[w], w);
							sp[w] = 0;
							Pred[w].clear();
						}

						//path counting, edge(v,w) on a shortest path?
						if (Utils::AreEqual(dist[w], distance + edgeDistance))
						{
							//sp[w] = sp[w] + edgeDistance*sp[v];
							sp[w] = sp[w] + sp[v];
							Pred[w].push_back(adjEdge.GetId());//if stores edge ids instead of predecessors vertices, so multiplicity will be possible
						}
					}
				}
			}
		}

		//Accumulation
		{
			btw_num_t c = 0;

			for (int64_t v = 0; v < vertices; v++)
			{
				delta[v] = 0;
			}

			while (S.size() != 0)
			{
				int64_t w = S.top();
				S.pop();

				for (auto edgeId : Pred[w])//go through edges on shortest paths, so we would know to which edge we should add edge betweenness value and to identify source vertex
				{
					int64_t v = graph->GetEdge(edgeId)->GetInput();//predecessor of w on shortest path from s
					#ifdef BTW_USE_EXTENSION
						c = (sp[v] / sp[w] * (((alphas ? alphas[s][w] : alpha[s]) * (betas ? betas[s][w] : beta[w])) + delta[w])); // Extension with vertex and edge importance
					#else
						c = (sp[v] / sp[w] * (1 + delta[w])); // No extension
					#endif

					edgeBetweenness[edgeId] = edgeBetweenness[edgeId] + c;	//save edge betweenness
					delta[v] = delta[v] + c;
				}
				if (w != s)
				{
					betweenness[w] = betweenness[w] + delta[w];
				}
			}
		}
	}

	delete[] Pred;
	delete[] dist;
	delete[] sp;
	delete[] delta;
	delete[] isInStack;
	return BetweennessResult(betweenness, edgeBetweenness);
}

BetweennessResult Betweenness::CalculateOpenMP(int64_t startVertex, int64_t endVertex, int64_t threads)
{
	//Each thread is using serial version
	int64_t vertices = graph->GetVertices();
	int64_t edges = graph->GetEdges();
	btw_num_t *betweenness = new btw_num_t[vertices];
	btw_num_t *edgeBetweenness = new btw_num_t[edges];

	omp_lock_t *lockArray = new omp_lock_t[vertices + edges];//locks for vertices and edges betweenness arrays
	for (size_t i = 0; i < vertices; i++)
	{
		betweenness[i] = 0;
		omp_init_lock(&lockArray[i]);
	}
	for (size_t i = 0; i < edges; i++)
	{
		edgeBetweenness[i] = 0;
		omp_init_lock(&lockArray[i + vertices]);
	}

	int64_t count = endVertex - startVertex;
	int64_t *rangesOfWork = nullptr;
	
#pragma omp parallel shared(betweenness, lockArray) num_threads(threads)
	{
#pragma omp single
		rangesOfWork = GetRangesOfWork(count, omp_get_num_threads());

		int64_t tid = omp_get_thread_num();
		int64_t start = startVertex + rangesOfWork[tid];
		int64_t end = startVertex + rangesOfWork[tid + 1];
		
		if (start < end)
		{
			//for low number of vertices if start is higher than max vertex id then this method will not modify betweenness
			BetweennessResult result = Calculate(start, end);
			btw_num_t *subBetweenness = result.VertexBetweenness;
			btw_num_t *subEdgeBetweenness = result.EdgeBetweenness;

			for (size_t i = 0; i < vertices; i++) {
				omp_set_lock(&lockArray[i]);
				betweenness[i] = betweenness[i] + subBetweenness[i];
				omp_unset_lock(&lockArray[i]);
			}

			for (size_t i = 0; i < edges; i++)
			{
				omp_set_lock(&lockArray[i + vertices]);
				edgeBetweenness[i] = edgeBetweenness[i] + subEdgeBetweenness[i];
				omp_unset_lock(&lockArray[i + vertices]);
			}

			delete[] subBetweenness;
			delete[] subEdgeBetweenness;
		}
	}

	for (size_t i = 0; i < vertices + edges; i++)
	{
		omp_destroy_lock(&lockArray[i]);
	}
	delete[] lockArray;
	delete[] rangesOfWork;

	return BetweennessResult(betweenness, edgeBetweenness);
}

BetweennessResult Betweenness::CalculateMpi(int64_t startVertex, int64_t endVertex, int64_t threads, int64_t chunkSize)
{
	//MASTER
	//while work not done
	//	receive request from slave
	//	if work done
	//		receive result
	//	else
	//		send work or if no more work then send termination message

	//SLAVE
	//while
	//	send request to master
	//	receive work
	//	if no more work
	//		terminate
	//	else
	//		calculate result
	//		send message to master to receive result
	//		send result to master

	int64_t vertices = graph->GetVertices();
	int64_t edges = graph->GetEdges();
	int size;
	int rank;
	MPI_Comm_size(MPI_COMM_WORLD, &size);
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);

	enum MessageTag { wantWork, work, result };
	int64_t jobStart = startVertex;
	int64_t jobEnd = endVertex;
	int64_t endsSended = 0;

	int64_t workThreads = threads;

	if (rank == 0)	//MASTER
	{
		btw_num_t *betweenness = new btw_num_t[vertices];
		btw_num_t *edgeBetweenness = new btw_num_t[edges];
		for (size_t i = 0; i < vertices; i++)
		{
			betweenness[i] = 0;
		}
		for (size_t i = 0; i < edges; i++)
		{
			edgeBetweenness[i] = 0;
		}

		if (size == 1)
		{
			if (workThreads == 1)
			{
				BetweennessResult result = Calculate(jobStart, jobEnd);
				betweenness = result.VertexBetweenness;
				edgeBetweenness = result.EdgeBetweenness;
			}
			else
			{
				BetweennessResult result = CalculateOpenMP(jobStart, jobEnd, workThreads);
				betweenness = result.VertexBetweenness;
				edgeBetweenness = result.EdgeBetweenness;
			}
		}
		else
		{
			#ifdef BTW_MPI_PREDICTION
			auto start_time = chrono::high_resolution_clock::now();
			int t = 0;
			#endif
			
			while (true)
			{
				//1 slave wants work, 0 slave wants send result
				int64_t wantWork;
				MPI_Request recvRequest;
				MPI_Irecv(&wantWork, 1, MPI_INT64_T, MPI_ANY_SOURCE, MessageTag::wantWork, MPI_COMM_WORLD, &recvRequest);
				MPI_Status status;
				MPI_Wait(&recvRequest, &status);
				int64_t slaveRank = status.MPI_SOURCE;
				int64_t flag = status.MPI_TAG;

				if (wantWork == 1)
				{
					int64_t work[2];

					if (jobStart < jobEnd)
					{
						work[0] = jobStart;	//from which vertex, -1 if no more work
						if (jobStart + chunkSize <= jobEnd)
						{
							work[1] = jobStart + chunkSize;	//to which vertex
						}
						else
						{
							//last chunk of work sended
							work[1] = jobEnd;
						}
					}
					else
					{
						work[0] = -1;
						//ended messages counter
						endsSended++;
					}


					MPI_Request sendRequest;
					MPI_Isend(&work, 2, MPI_INT64_T, slaveRank, MessageTag::work, MPI_COMM_WORLD, &sendRequest);	//no need to wait for receive
					MPI_Wait(&sendRequest, &status);
					jobStart += chunkSize;

					if (endsSended == size - 1)
					{
						cout << "master ended" << endl;
						break;
					}
				}
				else
				{
					btw_num_t *subBetweenness = new btw_num_t[vertices + edges];
					MPI_Irecv(subBetweenness, vertices + edges, MPI_TYPE, slaveRank, MessageTag::result, MPI_COMM_WORLD, &recvRequest);
					MPI_Wait(&recvRequest, &status);

					//save subBetweenness, maybe in new thread
					for (size_t i = 0; i < vertices; i++)
					{
						betweenness[i] = betweenness[i] + subBetweenness[i];
					}

					for (size_t i = 0; i < edges; i++)
					{
						edgeBetweenness[i] = edgeBetweenness[i] + subBetweenness[i + vertices];
					}
					
					#ifdef BTW_MPI_PREDICTION
					if (t % 10 == 0)
					{
						auto end_time = chrono::high_resolution_clock::now();
						auto time = end_time - start_time;
						auto duration = chrono::duration_cast<chrono::milliseconds>(time).count();

						double durationInSeconds = duration / 1000.0;
						double verticesPerSecond = jobStart / durationInSeconds;
						double estimatedDurationInSeconds = vertices / verticesPerSecond;

						cout << "Actual speed: " << verticesPerSecond << " v/s, estimated duration " << estimatedDurationInSeconds << "s, duration " << durationInSeconds << "s." << endl;
					}
					t++;
					#endif

					delete[] subBetweenness;
				}
			}
		}

		return BetweennessResult(betweenness, edgeBetweenness);
	}
	else	//SLAVE
	{
		int64_t wantWork;
		while (true)
		{
			wantWork = 1;
			MPI_Request sendRequest;
			MPI_Isend(&wantWork, 1, MPI_INT64_T, 0, MessageTag::wantWork, MPI_COMM_WORLD, &sendRequest);
			MPI_Status status;
			MPI_Wait(&sendRequest, &status);

			int64_t work[2];
			MPI_Request recvRequest;
			MPI_Irecv(&work, 2, MPI_INT64_T, 0, MessageTag::work, MPI_COMM_WORLD, &recvRequest);
			MPI_Wait(&recvRequest, &status);

			if (work[0] == -1)
			{
				//no more work
				break;
			}
			else
			{
				btw_num_t *results = new btw_num_t[vertices + edges];
				btw_num_t *subBetweenness;
				btw_num_t *subEdgeBetweenness;
				if (workThreads == 1)
				{
					BetweennessResult result = Calculate(work[0], work[1]);
					subBetweenness = result.VertexBetweenness;
					subEdgeBetweenness = result.EdgeBetweenness;
				}
				else
				{
					BetweennessResult result = CalculateOpenMP(work[0], work[1], workThreads);
					subBetweenness = result.VertexBetweenness;
					subEdgeBetweenness = result.EdgeBetweenness;
				}

				//merge two results
				for (size_t i = 0; i < vertices; i++)
				{
					results[i] = subBetweenness[i];
				}

				for (size_t i = 0; i < edges; i++)
				{
					results[i + vertices] = subEdgeBetweenness[i];
				}


				wantWork = 0;
				MPI_Isend(&wantWork, 1, MPI_INT64_T, 0, MessageTag::wantWork, MPI_COMM_WORLD, &sendRequest);
				MPI_Wait(&sendRequest, &status);
				MPI_Isend(results, vertices + edges, MPI_TYPE, 0, MessageTag::result, MPI_COMM_WORLD, &sendRequest);
				MPI_Wait(&sendRequest, &status);
				delete[] results;
				delete[] subBetweenness;
				delete[] subEdgeBetweenness;
			}
		}
	}

	return BetweennessResult(nullptr, nullptr);
}



Betweenness::~Betweenness()
{
}
