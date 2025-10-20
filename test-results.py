import filecmp
import os
import subprocess
import sys
import tempfile
import time
from shutil import copy

GRAPHS_DIR = os.path.join(os.path.dirname(__file__), "Graphs")
RESULT_DIR = os.path.join(GRAPHS_DIR, "Results")

GRAPHS = [
    "graph-prt-port",
    "graph-prt-lisbon",
    "graph-cze-brno",
    "graph-cze-ostrava"
]

if len(sys.argv) < 2:
    print("Usage: python test-results.py <binary>")
    exit(1)


BINARY = os.path.abspath(sys.argv[1])


def assert_same(out, ref, part):
    if not filecmp.cmp(out, ref):
        copy(out, os.path.join(RESULT_DIR, "out-{}.csv".format(part)))
        return False
    return True


for graph in GRAPHS:
    print("Testing {}".format(graph))
    start = time.time()

    graph_file = os.path.abspath(os.path.join(GRAPHS_DIR, "{}.csv".format(graph)))

    with tempfile.TemporaryDirectory() as cwd:
        res = subprocess.run([BINARY, "-v", "0", "-f", graph_file, "-o", "out"],
                             cwd=cwd,
                             stdout=subprocess.DEVNULL)
        total = time.time() - start

        out_edges = os.path.join(cwd, "out-edge.csv")
        ref_edges = os.path.join(RESULT_DIR, "{}-edge.csv".format(graph))
        if not assert_same(out_edges, ref_edges, "edge"):
            raise Exception("Bad edges")

        out_vertices = os.path.join(cwd, "out-vertex.csv")
        ref_vertices = os.path.join(RESULT_DIR, "{}-vertex.csv".format(graph))
        if not assert_same(out_vertices, ref_vertices, "vertex"):
            raise Exception("Bad vertices")

        print(total)
