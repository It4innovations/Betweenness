cmake_minimum_required(VERSION 3.13)
project(Betweenness CXX)

set(CMAKE_CXX_STANDARD 11)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native")
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -gdwarf-2")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -fsanitize=address")

if("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Intel")
  set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -xHost")
endif()

find_package(OpenMP REQUIRED COMPONENTS CXX)
find_package(MPI REQUIRED COMPONENTS CXX)

set(BTW_SOURCE Betweenness/Betweenness.cpp
                        Betweenness/BetweennessResult.cpp
                        Betweenness/Edge.cpp
                        Betweenness/KeyValuePair.cpp
                        Betweenness/Utils.cpp
                        Betweenness/WeightedDirectedGraph.cpp
                        Betweenness/CsvReader.cpp
                        Betweenness/main.cpp)

add_executable(betweenness-double ${BTW_SOURCE})
target_compile_definitions(betweenness-double PUBLIC -DNUM_DOUBLE)
target_link_libraries(betweenness-double MPI::MPI_CXX OpenMP::OpenMP_CXX)

add_executable(betweenness-float ${BTW_SOURCE})
target_compile_definitions(betweenness-float PUBLIC -DNUM_SINGLE)
target_link_libraries(betweenness-float MPI::MPI_CXX OpenMP::OpenMP_CXX)

add_executable(betweenness-double-ext ${BTW_SOURCE})
target_compile_definitions(betweenness-double-ext PUBLIC -DNUM_DOUBLE -DBTW_USE_EXTENSION)
target_link_libraries(betweenness-double-ext MPI::MPI_CXX OpenMP::OpenMP_CXX)


# Prediction
add_executable(betweenness-double-prediction ${BTW_SOURCE})
target_compile_definitions(betweenness-double-prediction PUBLIC -DNUM_DOUBLE -DBTW_MPI_PREDICTION)
target_link_libraries(betweenness-double-prediction MPI::MPI_CXX OpenMP::OpenMP_CXX)

add_executable(betweenness-float-prediction ${BTW_SOURCE})
target_compile_definitions(betweenness-float-prediction PUBLIC -DNUM_SINGLE -DBTW_MPI_PREDICTION)
target_link_libraries(betweenness-float-prediction MPI::MPI_CXX OpenMP::OpenMP_CXX)

add_executable(betweenness-double-ext-prediction ${BTW_SOURCE})
target_compile_definitions(betweenness-double-ext-prediction PUBLIC -DNUM_DOUBLE -DBTW_USE_EXTENSION -DBTW_MPI_PREDICTION)
target_link_libraries(betweenness-double-ext-prediction MPI::MPI_CXX OpenMP::OpenMP_CXX)
