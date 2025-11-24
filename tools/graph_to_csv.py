import csv

def get_osmid_from_data(data):
    osmid = data['osmid']
    if type(osmid) == list:
        osmid = osmid[0]

    return osmid


def save_graph_to_csv(graph, filename):
    with open(filename, 'w', newline='') as csv_file:
        csv_writer = csv.writer(csv_file, delimiter=';')
        csv_writer.writerow(['id1', 'id2', 'dist', 'edge_id'])

        for node_from, node_to, data in graph.edges(data=True):
            osmid = get_osmid_from_data(data)
            csv_writer.writerow([node_from, node_to, int(round(data['length'])), osmid])
