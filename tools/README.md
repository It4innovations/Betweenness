# Data Generation and Plotting

This directory contains scripts for obtaining graph data for betweenness centrality computation, as well as for visualization of the results after computation.
```bash
python main.py --help
```

## Download Graph Data
To download graph from OpenStreetMap, use the following command.
Specify the latitude and longitude of the center point, the perimeter in kilometers,
and an optional output path for the `graph.csv` file and `graph.pickle` file.
```bash
Usage: main.py generate-map-csv LATITUDE LONGITUDE PERIMETER_KM [--out_path OUT_PATH]
```

Example:
```bash
python main.py generate-map-csv 49.826172 18.249759 5 --out_path graph_folder
```

## Visualize Betweenness Centrality Results
To visualize the betweenness centrality results, use this command.
It requires the path to the betweenness centrality results CSV file and the graph pickle file.
It will generate picture of the graph with edges colored according to their betweenness centrality values
and save it to the specified output directory.

```bash
Usage: main.py visualize-result [OPTIONS] BETWEENNESS_RESULT_PATH GRAPH_PATH [--out_path OUT_PATH]
```

Example:
```bash
python main.py visualize-result out-edge.csv graph.pickle --out_path outdir
```