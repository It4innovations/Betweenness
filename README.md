# Betweenness centrality
C++ implementation of Betweenness algorithm according to *U. Brandes: On Variants of Shortest-Path Betweenness Centrality and their Generic Computation (2008)*.
Includes sequential and parallel versions (OpenMP and MPI).

The code has been developed and optimized for the [IT4Innovations Karolina cluster](https://docs.it4i.cz/en/docs/clusters/karolina/introduction/).

## Build instructions
1. Clone the repository
2. Run `compile.sh` script


## Variants
After successfull compilation the `Code/build` directory should contain three betweenness executables (`float`,`double` and `double-ext`).

The first two versions do not use the vertex and edge importance extension and differ only in the used floating point data type. The third version uses the importance extension along with the double precision floating point numbers.

## Usage

Sequential and OpenMP version (0,1):
```
betweenness-[variant] -f <file> -v <version> -w <weight> -s <start> -e <end> -ch <chunk> -t <threads> -a <alphas> -b <betas>
```

MPI version (2):
```
mpirun -n 36 betweenness-[variant] -f <file> -v <version> -w <weight> -s <start> -e <end> -ch <chunk> -t <threads> -a <alphas> -b <betas>
```

Parameters:
```
 <file>: 	File with graph in .csv format
 <version>: 	0 is serial[default], 1 is OpenMP version, 2 is MPI
 <start>: 	From which vertex id calculate betweenness [default=0]
 <end>: 	To which vertex id calculate [default=last vertex of graph]
 <chunk>: 	Size of work for mpi slave processes (number of vertices)
 <threads>: 	Used threads by parallel version or each slave process
 <alphas>: 	File with alpha values for node importance
 <betas>: 	File with beta values for node importance
```

## Acknowledgement
This work was supported by the European High-Performance Computing Joint Undertaking and its members, with top-up funding by the Ministry of Education, Youth and Sports of the Czech Republic (ID: MC2402); by the Ministry through the e-INFRA CZ project (ID: 90254); and by the InnovAIte Slovakia project under grant agreement No.~09I02-03-V01-00029, funded by the Slovak Recovery and Resilience Plan.


## LICENSE
This implementation of the Betweenness algorithm is licensed under the [New BSD License](LICENSE.md).

This repository contains information from the Open Street Map, which is made available here under the **Open Database License (ODbL)**. Full text of the ODbL is available at [https://opendatacommons.org/licenses/odbl/1.0/](https://opendatacommons.org/licenses/odbl/1.0/) or [here](../LICENSE.ODBL.md).
