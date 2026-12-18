#!/bin/bash
set -e
CDPATH= cd -- "$(dirname -- "$0")"

bin=Code/build/betweenness-double
if [[ ! -x $bin || ! -x $bin-ext ]]; then
    bash compile.sh
fi

tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT

printf 'id1;id2;dist;edge_id\n0;1;1;10\n1;2;1;11\n' > "$tmp/graph.csv"
printf 'NODE_ID;VALUE\n0;2\n' > "$tmp/alpha.csv"
# The destination columns are in reverse order.
printf 'ID;2;1;0\n0;2;1;1\n1;1;1;1\n2;1;1;1\n' > "$tmp/beta.csv"

check_scores() {
    printf 'ID;VALUE\n0;0.0000\n1;%d.0000\n2;0.0000\n' "$2" | diff -u - "$tmp/$1-vertex.csv"
    printf 'ID;VALUE\n10;%d.0000\n11;%d.0000\n' "$3" "$4" | diff -u - "$tmp/$1-edge.csv"
}

"$bin" -f "$tmp/graph.csv" -o "$tmp/standard"
check_scores standard 1 2 2

"$bin-ext" -f "$tmp/graph.csv" -a "$tmp/alpha.csv" -o "$tmp/weighted"
check_scores weighted 2 4 3

"$bin-ext" -f "$tmp/graph.csv" -b "$tmp/beta.csv" -o "$tmp/pair"
check_scores pair 2 3 3

printf 'ID;region\n0;A\n1;C\n2;B\n' > "$tmp/nodes.csv"
printf 'origin_region;destination_region;weight\nA;B;2\n' > "$tmp/regions.csv"
"$bin-ext" -f "$tmp/graph.csv" --regions "$tmp/nodes.csv" --region-weights "$tmp/regions.csv" -o "$tmp/regions"
check_scores regions 2 3 3

printf 'id1;id2;dist;edge_id\n0;1;0;10\n' > "$tmp/zero.csv"
if "$bin" -f "$tmp/zero.csv" -o "$tmp/zero" > /dev/null 2>&1; then
    echo "Accepted a zero-length edge" >&2
    exit 1
fi

printf 'NODE_ID;VALUE\n999;2\n' > "$tmp/unknown.csv"
if "$bin-ext" -f "$tmp/graph.csv" -a "$tmp/unknown.csv" -o "$tmp/bad" > /dev/null 2>&1; then
    echo "Accepted an unknown vertex" >&2
    exit 1
fi

echo "All tests passed."
