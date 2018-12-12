sh compile.sh

#load necessary modules
module load intel/2017c

#unzip OpenStreetMaps
unzip Graphs/experiment_graphs.zip -d Graphs/

#run BC algorithm on generated files
./Code/build/betweenness-double -f Graphs/graph-prt-port.csv

#clean
sh clean.sh