import click
import pickle
import os
import osmnx as ox

from graph_to_csv import save_graph_to_csv
from result_visualization import visualize_result_from_csv

@click.group()
def cli():
    pass


@cli.command()
@click.argument('latitude', type=float, required=True)
@click.argument('longitude', type=float, required=True)
@click.argument('perimeter_km', type=click.FloatRange(2, 30), required=True)
@click.option('--out_path', default='outdir', help='Output directory for the generated map CSV and graph pickle')
def generate_map_csv(latitude, longitude, perimeter_km, out_path):
    if os.path.splitext(out_path)[1]:
        print(f"Error: {out_path} should be a directory path, not a file path.")
        return

    if not os.path.exists(out_path):
        os.makedirs(out_path)
    elif os.path.exists(os.path.join(out_path, 'graph.csv')) or os.path.exists(os.path.join(out_path, 'graph.pickle')):
        print(f"Warning: Output directory {out_path} already contains graph.csv or graph.pickle. "
              f"Consider choosing a different directory or renaming existing files.")

    try:
        graph = ox.graph_from_point((latitude, longitude), dist=perimeter_km * 1000, simplify=False)
    except:
        print('Error: Could not generate graph for given location.')
        return

    save_graph_to_csv(graph, os.path.join(out_path, 'graph.csv'))

    graph_pickle_path = os.path.join(out_path, 'graph.pickle')
    out_data = {
        'latitude': latitude,
        'longitude': longitude,
        'perimeter_km': perimeter_km,
        'graph': graph
        }
    with open(graph_pickle_path, 'wb') as graph_file:
        pickle.dump(out_data, graph_file)
    print(f'Map saved to {graph_pickle_path}')


@cli.command()
@click.argument('betweenness_result_path', required=True)
@click.argument('graph_path', required=True)
@click.option('--out_path', default='outdir/', help='Output directory for the visualization image')
def visualize_result(betweenness_result_path, graph_path, out_path='outdir/'):
    with open(graph_path, 'rb') as graph_file:
        graph_data = pickle.load(graph_file)

    output_path = os.path.join(out_path, 'betweenness.png')
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    visualize_result_from_csv(betweenness_result_path, output_path, graph_data)


def main():
    cli()


if __name__ == '__main__':
    main()
