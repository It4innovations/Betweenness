sh compile.sh

#load necessary modules
ml intel/2022a

#unzip OpenStreetMaps
unzip Graphs/experiment_graphs.zip -d Graphs/

#run BC algorithm on generated files
./Code/build/betweenness-double -f Graphs/graph-prt-port.csv

#clean
sh clean.sh