import osmnx as ox
import networkx as nx
import numpy as np
import matplotlib.pyplot as plt
from graph_to_csv import get_osmid_from_data
from matplotlib import cm
from matplotlib.axes import Axes
from matplotlib.colors import Normalize, LinearSegmentedColormap


def get_colormap():
    colors = ['green', 'orange', 'darkred']
    positions = [0, 0.5, 1]
    cmap = LinearSegmentedColormap.from_list('custom_colormap', list(zip(positions, colors)))
    return cmap


def get_normalize_function_for_dict_values(dictionary):
    values_ndarr = np.array(list(dictionary.values()))
    res_func = Normalize(vmin=np.min(values_ndarr), vmax=np.max(values_ndarr))
    return res_func


def get_plot_style_for_edges(graph, edge_values):
    cmap = get_colormap()
    norm_edge_value = get_normalize_function_for_dict_values(edge_values)

    e_colors = []
    e_sizes = []
    for u, v, key, data in graph.edges(keys=True, data=True):
        osmid = int(get_osmid_from_data(data))
        if osmid in edge_values:
            edge_value = norm_edge_value(edge_values[osmid])
            edge_color = cmap(edge_value)
            e_colors.append(edge_color)
            e_sizes.append(edge_value * 2 + 0.2)
        else:
            e_colors.append('grey')
            e_sizes.append(0.3)

    mappable = cm.ScalarMappable(norm=norm_edge_value, cmap=cmap)
    return e_colors, e_sizes, mappable


def plot_graph(graph_data: dict,
                 ax: Axes,
                 edge_values: dict
                 ):
    # check if graph has already been plotted
    if ax is None:
        ax = plt.gca()

    graph = graph_data['graph']
    e_colors, e_sizes, mappable = get_plot_style_for_edges(graph, edge_values)

    fig, ax = ox.plot_graph(graph, ax=ax, node_size=0, show=False, edge_color=e_colors, edge_linewidth=e_sizes)
    plt.colorbar(mappable, ax=ax)
    plt.title(f"""Betweenness algorithm result for location {graph_data['latitude']}, {graph_data['longitude']} (perimeter: {graph_data['perimeter_km']} km)
    graph has {graph.number_of_nodes()} nodes and {graph.number_of_edges()} edges""", fontsize=15, y=-0.05)
    return fig, ax