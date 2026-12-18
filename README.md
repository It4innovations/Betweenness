# Betweenness centrality

C++ implementation of Brandes' algorithm for vertex and edge betweenness on directed graphs. It runs sequentially, with OpenMP, with MPI or with both.

Edge lengths determine the shortest paths. Origin–destination weights determine how much each pair contributes to the scores. When several shortest paths connect two vertices, they share the pair's weight equally. Unreachable pairs contribute zero. Vertex scores exclude the endpoints of each path.

## Build and test

Run from the repository root with CMake 3.13 or later, a C++11 compiler with OpenMP support and the MPI development libraries.

```bash
bash compile.sh
bash test.sh
```

On [Karolina](https://docs.it4i.cz/en/docs/clusters/karolina/introduction/), the original build uses the Intel 2022a toolchain. Load the module in the same shell you use to run the binaries.

```bash
ml intel/2022a
bash compile.sh --karolina
```

The test uses temporary files. `bash clean.sh` removes only `Code/build`.

| Executable in `Code/build` | Score precision | Origin–destination weights |
| --- | --- | --- |
| `betweenness-float` | Single | Uniform |
| `betweenness-double` | Double | Uniform |
| `betweenness-double-ext` | Double | Uniform, endpoint or pair weights |

Each executable also has a `-prediction` build that estimates the total runtime during multi-rank MPI runs.

## Examples

Run these commands in order. The graph has two directed edges and one intermediate vertex.

```bash
mkdir -p example
cd example
bin=../Code/build

cat > graph.csv <<'CSV'
id1;id2;dist;edge_id
0;1;1;10
1;2;1;11
CSV
```

### Standard betweenness

Every reachable pair has weight 1.

```bash
"$bin/betweenness-double" -f graph.csv -o standard
```

### Endpoint weights

The weight of a pair (s, t) is α(s) × β(t). Use `-a` for origins and `-b` for destinations. Omitted factors default to 1. This example doubles all journeys starting at vertex 0.

```bash
printf 'NODE_ID;VALUE\n0;2\n' > alpha.csv
"$bin/betweenness-double-ext" -f graph.csv -a alpha.csv -o weighted
```

### Pair weights

To double only the journey from 0 to 2, set its entry in the origin–destination matrix to 2. Rows identify origins and column headers identify destinations. Each axis must contain every vertex ID exactly once. Their order can differ.

```bash
cat > beta.csv <<'CSV'
ID;0;1;2
0;1;1;2
1;1;1;1
2;1;1;1
CSV
"$bin/betweenness-double-ext" -f graph.csv -b beta.csv -o pair
```

Both `-a` and `-b` accept a vector or a matrix. If you supply both, the program multiplies their factors for each ordered pair. Each dense matrix requires about 8 × N² bytes per MPI rank for N vertices.

### Region pairs

For larger graphs, assign each vertex to a region and list the pairs whose weights change. The following example gives the same scores as the matrix above.

```bash
printf 'ID;region\n0;A\n1;C\n2;B\n' > nodes.csv
printf 'origin_region;destination_region;weight\nA;B;2\n' > region_weights.csv

"$bin/betweenness-double-ext" -f graph.csv -o regions \
    --regions nodes.csv --region-weights region_weights.csv
```

Every vertex must have one region. The assignment file also accepts `ID;OSM_ID;region`, using the first column to match graph IDs. Unlisted pairs, including B → A in this example, keep weight 1. This mode stores only the assignments and listed pairs. Use it separately from `-a` and `-b`.

### Expected scores

| Case | Vertex 1 | Edge 10 | Edge 11 |
| --- | ---: | ---: | ---: |
| Standard | 1 | 2 | 2 |
| Origin 0 doubled | 2 | 4 | 3 |
| Only 0 → 2 doubled | 2 | 3 | 3 |
| Region A → B doubled | 2 | 3 | 3 |

Vertices 0 and 2 have zero betweenness in all four cases.

## Parallel execution

From the repository root, the following commands run the Ostrava graph with OpenMP and hybrid MPI/OpenMP. The files in `Beta/` contain sample destination weights for this graph.

```bash
graph=Graphs/experiment_graphs/graph-cze-ostrava.csv
Code/build/betweenness-double -f "$graph" -v 1 -t 4 -o ostrava
mpirun -n 3 Code/build/betweenness-double-ext -f "$graph" -v 2 -t 2 -ch 100 \
    -b Beta/beta_m2.txt -o ostrava-weighted
```

With multiple MPI ranks, rank 0 distributes source vertices and collects the scores. Set `-t 1` for one thread per worker.

| Option | Meaning | Default |
| --- | --- | --- |
| `-f` | Graph CSV | `graph.csv` |
| `-o` | Output prefix | `out` |
| `-v` | 0 sequential, 1 OpenMP, 2 MPI | 0 |
| `-s` | First source index, inclusive | 0 |
| `-e` | End of source range, exclusive | Vertex count |
| `-ch` | Sources per MPI batch | 100 |
| `-t` | Threads per process | 1 |
| `--zero-length` | Positive replacement for zero lengths, in the graph's units | Reject zero lengths |

The reader assigns source indices in order of first appearance in the graph. Use the original vertex IDs in all weight files. Run an executable with `--help` for its options.

## CSV files

All files use a header and semicolon separators. Graph rows follow `id1;id2;dist;edge_id`. Each row represents one direction. Use unique edge IDs and positive lengths in a single unit, with up to three decimal places. The program stores distances as integer thousandths of that unit. Pair and endpoint weights must be finite and nonnegative. A zero weight excludes the corresponding journeys.

Some older graphs in `Graphs/experiment_graphs/` contain lengths rounded to zero. Where possible, regenerate them from the original lengths. The exporter in `tools/` writes integer millimetres and assigns a separate ID to each directed edge. If you choose a replacement for a legacy graph, for example `--zero-length 0.001` for one millimetre in a graph measured in metres, the program reports the number of replacements. This can change shortest paths.

Results are unnormalised. The program writes `<prefix>-vertex.csv` and `<prefix>-edge.csv` with columns `ID;VALUE` and four decimal places. Match rows by ID when comparing runs.

## Reference

U. Brandes (2008). [On variants of shortest-path betweenness centrality and their generic computation](https://www.sciencedirect.com/science/article/pii/S0378873307000731). *Social Networks*, 30(2), 136–145.

## Acknowledgements

This work was supported by the European High-Performance Computing Joint Undertaking and its members, with top-up funding from the Ministry of Education, Youth and Sports of the Czech Republic (MC2402). The Ministry also supported the work through the e-INFRA CZ project (90254). Additional support came from the InnovAIte Slovakia project under grant agreement No. 09I02-03-V01-00029, funded by the Slovak Recovery and Resilience Plan.

## License

The code is distributed under the [New BSD License](LICENSE.md).

The repository includes data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), available under the [Open Database License (ODbL) 1.0](LICENSE.ODBL.md).
