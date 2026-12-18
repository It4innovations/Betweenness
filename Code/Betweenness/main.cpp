#include "Betweenness.h"
#include <algorithm>
#include <chrono>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <memory>
#include <stdexcept>
#include <unordered_set>

using VertexMap = unordered_map<int64_t, int64_t>;

struct Options
{
	string file = "graph.csv";
	string output = "out";
	string alpha, beta, regions, regionWeights;
	int64_t version = 0;
	int64_t threads = 1;
	int64_t chunk = 100;
	int64_t start = 0;
	int64_t end = -1;
	int64_t zeroLength = 0;
};

void PrintUsage(const char *program)
{
	cout << "Usage: " << program << " -f graph.csv [options]\n"
	     << "  -o prefix        Output prefix (default out)\n"
	     << "  -v version       0 serial (default), 1 OpenMP, 2 MPI\n"
	     << "  -s start         First source index (default 0)\n"
	     << "  -e end           Exclusive end index (default vertex count)\n"
	     << "  -ch chunk        Sources per MPI batch (default 100)\n"
	     << "  -t threads       OpenMP threads per process (default 1)\n"
	     << "  --zero-length n  Replace zero lengths with n in the graph's units\n";
#ifdef BTW_USE_EXTENSION
	cout << "  -a file          Origin factors or a labelled OD matrix\n"
	     << "  -b file          Destination factors or a labelled OD matrix\n"
	     << "  --regions file --region-weights file  Vertex regions and directed pair weights\n";
#endif
}

int64_t ReadInteger(const string &text)
{
	char *end;
	errno = 0;
	auto value = strtoll(text.c_str(), &end, 10);
	if (errno || text.empty() || end != text.c_str() + text.size())
		throw runtime_error("Invalid integer '" + text + "'");
	return value;
}

// Keep path lengths exact, including ties such as 0.1 + 0.2 and 0.3.
int64_t ReadLength(string text)
{
	auto point = text.find('.');
	size_t decimals = 0;
	if (point != string::npos)
	{
		decimals = text.size() - point - 1;
		text.erase(point, 1);
	}
	if (text.empty() || decimals > 3 || text.find_first_not_of("0123456789") != string::npos)
		throw runtime_error("Expected a nonnegative length with at most three decimal places");
	text.append(3 - decimals, '0');
	return ReadInteger(text);
}

Options ReadOptions(int argc, char **argv)
{
	Options opt;
	set<string> seen;
	for (int i = 1; i < argc; i += 2)
	{
		string arg = argv[i];
		if (!seen.insert(arg).second) throw runtime_error("Repeated option " + arg);
		if (i + 1 == argc || !argv[i + 1][0]) throw runtime_error("Missing value for " + arg);
		string value = argv[i + 1];
		if (arg == "-f") opt.file = value;
		else if (arg == "-o") opt.output = value;
		else if (arg == "-a") opt.alpha = value;
		else if (arg == "-b") opt.beta = value;
		else if (arg == "--regions") opt.regions = value;
		else if (arg == "--region-weights") opt.regionWeights = value;
		else if (arg == "-v") opt.version = ReadInteger(value);
		else if (arg == "-s") opt.start = ReadInteger(value);
		else if (arg == "-e") opt.end = ReadInteger(value);
		else if (arg == "-ch") opt.chunk = ReadInteger(value);
		else if (arg == "-t") opt.threads = ReadInteger(value);
		else if (arg == "--zero-length") opt.zeroLength = ReadLength(value);
		else throw runtime_error("Unknown option " + arg);
	}

	if (opt.version < 0 || opt.version > 2) throw runtime_error("Use -v 0, 1 or 2");
	if (opt.threads < 1 || opt.threads > numeric_limits<int>::max() || opt.chunk < 1)
		throw runtime_error("Thread and chunk counts must be positive and in range");
	if (opt.start < 0 || (seen.count("-e") && opt.end <= opt.start))
		throw runtime_error("Expected 0 <= start < end");
	if (seen.count("--zero-length") && opt.zeroLength == 0)
		throw runtime_error("--zero-length requires a positive replacement");
	if (opt.regions.empty() != opt.regionWeights.empty())
		throw runtime_error("Specify both --regions and --region-weights");
	if (!opt.regions.empty() && (!opt.alpha.empty() || !opt.beta.empty()))
		throw runtime_error("Use either region weights or -a and -b");
#ifndef BTW_USE_EXTENSION
	if (!opt.alpha.empty() || !opt.beta.empty() || !opt.regions.empty())
		throw runtime_error("Importance weights require betweenness-double-ext");
#endif
	return opt;
}

class InputFile
{
	string name;
	ifstream file;
	size_t line = 0;
	size_t columns = 0;
public:
	CsvReader row{';'};

	explicit InputFile(const string &path) : name(path), file(path)
	{
		if (!file) throw runtime_error("Cannot open " + name);
		if (!(file >> row)) throw runtime_error(name + " is empty");
		columns = row.size();
		line = 1;
	}

	runtime_error Error(const string &message) const
	{
		return runtime_error(name + ":" + to_string(line) + ": " + message);
	}

	bool Next()
	{
		if (!(file >> row))
		{
			if (file.bad()) throw Error("Read error");
			if (line == 1) throw Error("No data rows");
			return false;
		}
		++line;
		if (row.size() != columns) throw Error("Expected " + to_string(columns) + " columns");
		return true;
	}

	btw_num_t Weight(size_t column) const
	{
		const auto &text = row[column];
		char *end;
		errno = 0;
		double value = strtod(text.c_str(), &end);
		if (errno || text.empty() || end != text.c_str() + text.size() || !isfinite(value) || value < 0)
			throw Error("Invalid weight '" + text + "'");
		return value;
	}

	int64_t Vertex(size_t column, const VertexMap &ids) const
	{
		auto it = ids.find(ReadInteger(row[column]));
		if (it == ids.end()) throw Error("Unknown vertex " + row[column]);
		return it->second;
	}
};

btw_num_t **ReadImportance(const string &path, const VertexMap &ids, btw_num_t *importance)
{
	if (path.empty()) return nullptr;

	InputFile in(path);
	const auto &row = in.row;
	const size_t n = ids.size();
	vector<bool> seen(n);
	if (row.size() == 2 && (row[0] == "NODE_ID" || row[0] == "ID") && row[1] == "VALUE")
	{
		while (in.Next())
		{
			auto id = in.Vertex(0, ids);
			if (seen[id]) throw in.Error("Duplicate vertex " + row[0]);
			seen[id] = true;
			importance[id] = in.Weight(1);
		}
		return nullptr;
	}

	if (row.size() != n + 1) throw in.Error("Expected NODE_ID;VALUE or one column per vertex");
	vector<int64_t> columns;
	for (size_t j = 1; j <= n; ++j)
	{
		auto id = in.Vertex(j, ids);
		if (seen[id]) throw in.Error("Duplicate destination " + row[j]);
		seen[id] = true;
		columns.push_back(id);
	}

	// Rows and columns may be in different orders.
	auto matrix = new btw_num_t*[n]();
	try
	{
		size_t rows = 0;
		while (in.Next())
		{
			auto id = in.Vertex(0, ids);
			if (matrix[id]) throw in.Error("Duplicate origin " + row[0]);
			matrix[id] = new btw_num_t[n];
			for (size_t j = 0; j < n; ++j)
				matrix[id][columns[j]] = in.Weight(j + 1);
			++rows;
		}
		if (rows != n) throw in.Error("Missing origin rows");
	}
	catch (...)
	{
		Utils::DeallocateMatrix(matrix, n);
		throw;
	}
	return matrix;
}

void ReadRegions(const Options &opt, const VertexMap &ids, WeightedDirectedGraph &graph)
{
	InputFile nodes(opt.regions);
	const auto &row = nodes.row;
	if ((row.size() != 2 && row.size() != 3) || row[0] != "ID" ||
	    (row.size() == 3 && row[1] != "OSM_ID") || row[row.size() - 1] != "region")
		throw nodes.Error("Expected ID;region or ID;OSM_ID;region");

	unordered_map<string, size_t> labels;
	vector<size_t> regions(ids.size(), ids.size());
	size_t count = 0;
	while (nodes.Next())
	{
		auto id = nodes.Vertex(0, ids);
		if (regions[id] != ids.size()) throw nodes.Error("Duplicate vertex " + row[0]);
		const auto &label = row[row.size() - 1];
		if (label.empty()) throw nodes.Error("Missing region");
		regions[id] = labels.emplace(label, labels.size()).first->second;
		++count;
	}
	if (count != ids.size()) throw nodes.Error("Missing vertex assignments");

	InputFile pairs(opt.regionWeights);
	const auto &pair = pairs.row;
	if (pair.size() != 3 || pair[0] != "origin_region" || pair[1] != "destination_region" || pair[2] != "weight")
		throw pairs.Error("Expected origin_region;destination_region;weight");

	vector<unordered_map<size_t, btw_num_t>> weights(labels.size());
	while (pairs.Next())
	{
		auto from = labels.find(pair[0]);
		auto to = labels.find(pair[1]);
		if (from == labels.end() || to == labels.end()) throw pairs.Error("Unknown region");
		if (!weights[from->second].emplace(to->second, pairs.Weight(2)).second)
			throw pairs.Error("Duplicate region pair");
	}
	graph.SetRegions(std::move(regions), std::move(weights));
}

unique_ptr<WeightedDirectedGraph> ReadGraph(const Options &opt, int rank, vector<int64_t> &vertexIds, vector<int64_t> &edgeIds)
{
	InputFile in(opt.file);
	const auto &row = in.row;
	if (row.size() != 4 || row[0] != "id1" || row[1] != "id2" || row[2] != "dist" || row[3] != "edge_id")
		throw in.Error("Expected id1;id2;dist;edge_id");

	VertexMap ids;
	auto vertex = [&](int64_t id) {
		auto entry = ids.emplace(id, ids.size());
		if (entry.second && rank == 0) vertexIds.push_back(id);
		return entry.first->second;
	};

	vector<Edge> edges;
	unordered_set<int64_t> seen;
	int64_t maxLength = 0;
	size_t replaced = 0;
	while (in.Next())
	{
		auto from = vertex(ReadInteger(row[0]));
		auto to = vertex(ReadInteger(row[1]));
		int64_t length;
		try
		{
			length = ReadLength(row[2]);
		}
		catch (const runtime_error &e)
		{
			throw in.Error(e.what());
		}
		auto edge = ReadInteger(row[3]);
		if (!seen.insert(edge).second) throw in.Error("Duplicate edge ID " + row[3]);
		if (length == 0)
		{
			if (!opt.zeroLength) throw in.Error("Zero length on edge " + row[3]);
			length = opt.zeroLength;
			++replaced;
		}
		maxLength = max(maxLength, length);
		edges.emplace_back(edges.size(), from, to, length);
		if (rank == 0) edgeIds.push_back(edge);
	}
	if (rank == 0 && replaced) cerr << "Replaced " << replaced << " zero lengths with " << opt.zeroLength / 1000.0 << endl;
	if (maxLength > (numeric_limits<int64_t>::max() - 1) / int64_t(ids.size()))
		throw in.Error("Path lengths may overflow, use a coarser unit");

	unique_ptr<WeightedDirectedGraph> graph(new WeightedDirectedGraph(ids.size(), std::move(edges)));
	for (int64_t i = 0; i < graph->GetEdges(); ++i)
	{
		auto edge = graph->GetEdge(i);
		graph->AddEdge(i, edge->GetInput(), edge->GetOutput(), edge->GetWeight());
	}
	graph->SetAlphas(ReadImportance(opt.alpha, ids, graph->GetAlpha()));
	graph->SetBetas(ReadImportance(opt.beta, ids, graph->GetBeta()));
	if (!opt.regions.empty()) ReadRegions(opt, ids, *graph);
	return graph;
}

void WriteResult(const string &path, const vector<int64_t> &ids, const btw_num_t *scores)
{
	ofstream file(path);
	if (!file) throw runtime_error("Cannot open " + path);
	file << "ID;VALUE\n" << fixed << setprecision(4);
	for (size_t i = 0; i < ids.size(); ++i)
	{
		if (!isfinite(scores[i])) throw runtime_error("Non-finite score for ID " + to_string(ids[i]));
		file << ids[i] << ';' << scores[i] << '\n';
	}
	file.close();
	if (!file) throw runtime_error("Cannot write " + path);
}

void Run(Options opt, int rank, int size)
{
	vector<int64_t> vertexIds, edgeIds;
	auto graph = ReadGraph(opt, rank, vertexIds, edgeIds);
	if (opt.end == -1) opt.end = graph->GetVertices();
	if (opt.start >= opt.end || opt.end > graph->GetVertices())
		throw runtime_error("Source range exceeds the vertex count");
	if (opt.version == 2 && size > 1 && graph->GetVertices() + graph->GetEdges() > numeric_limits<int>::max())
		throw runtime_error("Result too large for a single MPI message");

	if (rank == 0)
	{
		cout << "Graph: " << opt.file << endl;
		if (!opt.alpha.empty()) cout << "Alpha: " << opt.alpha << endl;
		if (!opt.beta.empty()) cout << "Beta: " << opt.beta << endl;
		if (!opt.regions.empty()) cout << "Regions: " << opt.regions << ", weights: " << opt.regionWeights << endl;
		cout << "Input graph contained: " << graph->GetVertices() << " vertices and " << graph->GetEdges() << " edges." << endl;
		cout << "Sources [" << opt.start << ", " << opt.end << "), version " << opt.version
		     << ", processes " << size << ", threads " << opt.threads << endl;
	}

	Betweenness bb(*graph);
	auto start = chrono::steady_clock::now();
	BetweennessResult result;
	if (opt.version == 0) result = bb.Calculate(opt.start, opt.end);
	else if (opt.version == 1) result = bb.CalculateOpenMP(opt.start, opt.end, opt.threads);
	else result = bb.CalculateMpi(opt.start, opt.end, opt.threads, opt.chunk);

	if (rank == 0)
	{
		unique_ptr<btw_num_t[]> vertices(result.VertexBetweenness);
		unique_ptr<btw_num_t[]> edges(result.EdgeBetweenness);
		auto elapsed = chrono::steady_clock::now() - start;
		cout << "Betweenness took " << chrono::duration_cast<chrono::milliseconds>(elapsed).count() << " ms to run.\n";
		WriteResult(opt.output + "-edge.csv", edgeIds, edges.get());
		WriteResult(opt.output + "-vertex.csv", vertexIds, vertices.get());
	}
}

int main(int argc, char **argv)
{
	int rank, size, provided;
	MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &provided);
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	MPI_Comm_size(MPI_COMM_WORLD, &size);

	int status = 0;
	try
	{
		if (argc == 2 && (string(argv[1]) == "-h" || string(argv[1]) == "-help" || string(argv[1]) == "--help"))
		{
			if (rank == 0) PrintUsage(argv[0]);
		}
		else
		{
			auto opt = ReadOptions(argc, argv);
			if (opt.version && opt.threads > 1 && provided < MPI_THREAD_FUNNELED)
				throw runtime_error("MPI does not support threaded execution");
			Run(opt, rank, size);
		}
	}
	catch (const exception &e)
	{
		cerr << e.what() << endl;
		status = 1;
		if (size > 1) MPI_Abort(MPI_COMM_WORLD, status);
	}
	MPI_Finalize();
	return status;
}
