.RECIPEPREFIX = >
CC     = gcc
MPICC  = mpicc
CFLAGS ?= -O3 -std=gnu11 -Wall

all: gen_graph bfs_seq bfs_pthreads bfs_openmp bfs_mpi

gen_graph: gen_graph.c
> $(CC) $(CFLAGS) -o $@ $<

bfs_seq: bfs_seq.c graph.h
> $(CC) $(CFLAGS) -o $@ $<

bfs_pthreads: bfs_pthreads.c graph.h
> $(CC) $(CFLAGS) -pthread -o $@ $<

bfs_openmp: bfs_openmp.c graph.h
> $(CC) $(CFLAGS) -fopenmp -o $@ $<

bfs_mpi: bfs_mpi.c graph.h
> $(MPICC) $(CFLAGS) -o $@ $<

clean:
> rm -f gen_graph bfs_seq bfs_pthreads bfs_openmp bfs_mpi *.tmp

.PHONY: all clean
