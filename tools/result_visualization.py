import csv
import matplotlib.pyplot as plt
from plot import plot_graph

def visualize_result_from_csv(input_path, output_path, graph_data):
    with open(input_path, 'r') as f:
        bc_dict = {}
        next(f)
        for line in f:
            line = line.strip()
            if line:
                edge_id, bc = line.split(';')
                bc_dict[int(edge_id)] = float(bc)

        fig, ax = plot_graph(graph_data,
                         plt.gca(),
                         bc_dict
                         )

        size = fig.get_size_inches()
        new_size = 20
        size[1] = size[1] * new_size / size[0]
        size[0] = new_size
        fig.set_size_inches(size)

        plt.savefig(output_path)
