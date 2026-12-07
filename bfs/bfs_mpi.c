// bfs_mpi.c - BFS на MPI, вершины делятся блоками между процессами
#include <mpi.h>
#include "graph.h"

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, P;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &P);
    if (argc < 2) {
        if (rank == 0) fprintf(stderr, "Использование: mpirun -np P %s graph.bin [src] [out]\n", argv[0]);
        MPI_Finalize();
        return 1;
    }
    int64_t src = argc > 2 ? atoll(argv[2]) : 0;
    const char *out = argc > 3 ? argv[3] : NULL;

    double t0 = MPI_Wtime();
    int64_t hdr[2] = {0, 0};
    int32_t *edges = NULL;
    if (rank == 0) read_edges(argv[1], &hdr[0], &hdr[1], &edges);
    MPI_Bcast(hdr, 2, MPI_INT64_T, 0, MPI_COMM_WORLD);
    int64_t n = hdr[0], m = hdr[1];
    if (rank != 0) edges = (int32_t *)malloc(sizeof(int32_t) * 2 * m + 1);
    for (int64_t off = 0; off < 2 * m; off += (1 << 30)) {
        int64_t cnt = 2 * m - off < (1 << 30) ? 2 * m - off : (1 << 30);
        MPI_Bcast(edges + off, (int)cnt, MPI_INT32_T, 0, MPI_COMM_WORLD);
    }

    int64_t B = (n + P - 1) / P;
    int64_t lo = rank * B; if (lo > n) lo = n;
    int64_t hi = lo + B;   if (hi > n) hi = n;
    int64_t nloc = hi - lo;
    csr_t g = build_csr(n, m, edges, lo, hi);
    free(edges);
    double t_read = MPI_Wtime() - t0;

    int32_t *dist = (int32_t *)malloc(sizeof(int32_t) * (nloc + 1));
    int32_t *frontier = (int32_t *)malloc(sizeof(int32_t) * (nloc + 1));
    int32_t *next = (int32_t *)malloc(sizeof(int32_t) * (nloc + 1));
    int *scount = (int *)malloc(sizeof(int) * P), *sdispl = (int *)malloc(sizeof(int) * P);
    int *rcount = (int *)malloc(sizeof(int) * P), *rdispl = (int *)malloc(sizeof(int) * P);
    int *fillpos = (int *)malloc(sizeof(int) * P);
    int64_t scap = 1024, rcap = 1024;
    int32_t *sbuf = (int32_t *)malloc(sizeof(int32_t) * scap);
    int32_t *rbuf = (int32_t *)malloc(sizeof(int32_t) * rcap);

    MPI_Barrier(MPI_COMM_WORLD);
    double t1 = MPI_Wtime();

    for (int64_t i = 0; i < nloc; i++) dist[i] = -1;
    int64_t fsize = 0;
    if (src >= lo && src < hi) { dist[src - lo] = 0; frontier[fsize++] = (int32_t)src; }
    int32_t level = 0;

    for (;;) {

// 1) свои соседи - сразу, чужие - считаем по владельцам
        int64_t nsize = 0;
        for (int p = 0; p < P; p++) scount[p] = 0;
        for (int64_t i = 0; i < fsize; i++) {
            int64_t u = frontier[i] - lo;
            for (int64_t k = g.off[u]; k < g.off[u + 1]; k++) {
                int32_t v = g.adj[k];
                if (v >= lo && v < hi) {
                    if (dist[v - lo] < 0) { dist[v - lo] = level + 1; next[nsize++] = v; }
                } else {
                    scount[v / B]++;
                }
            }
        }
        int64_t stotal = 0;
        for (int p = 0; p < P; p++) { sdispl[p] = (int)stotal; stotal += scount[p]; }
        if (stotal > scap) { scap = stotal; sbuf = (int32_t *)realloc(sbuf, sizeof(int32_t) * scap); }
        for (int p = 0; p < P; p++) fillpos[p] = sdispl[p];
        for (int64_t i = 0; i < fsize && stotal > 0; i++) {
            int64_t u = frontier[i] - lo;
            for (int64_t k = g.off[u]; k < g.off[u + 1]; k++) {
                int32_t v = g.adj[k];
                if (v < lo || v >= hi) sbuf[fillpos[v / B]++] = v;
            }
        }

// 2) обмен с другими процессами
        MPI_Alltoall(scount, 1, MPI_INT, rcount, 1, MPI_INT, MPI_COMM_WORLD);
        int64_t rtotal = 0;
        for (int p = 0; p < P; p++) { rdispl[p] = (int)rtotal; rtotal += rcount[p]; }
        if (rtotal > rcap) { rcap = rtotal; rbuf = (int32_t *)realloc(rbuf, sizeof(int32_t) * rcap); }
        MPI_Alltoallv(sbuf, scount, sdispl, MPI_INT32_T,
                      rbuf, rcount, rdispl, MPI_INT32_T, MPI_COMM_WORLD);

// 3) помечаем полученные вершины
        for (int64_t i = 0; i < rtotal; i++) {
            int32_t v = rbuf[i];
            if (dist[v - lo] < 0) { dist[v - lo] = level + 1; next[nsize++] = v; }
        }

// 4) конец, если новых вершин нет ни у кого
        int64_t global = 0;
        MPI_Allreduce(&nsize, &global, 1, MPI_INT64_T, MPI_SUM, MPI_COMM_WORLD);
        int32_t *tmp = frontier; frontier = next; next = tmp;
        fsize = nsize;
        level++;
        if (global == 0) break;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double t_bfs = MPI_Wtime() - t1;

    int mycount = (int)nloc;
    int *counts = NULL, *displs = NULL;
    int32_t *all = NULL;
    if (rank == 0) {
        counts = (int *)malloc(sizeof(int) * P);
        displs = (int *)malloc(sizeof(int) * P);
        all = (int32_t *)malloc(sizeof(int32_t) * n);
    }
    MPI_Gather(&mycount, 1, MPI_INT, counts, 1, MPI_INT, 0, MPI_COMM_WORLD);
    if (rank == 0) { int s = 0; for (int p = 0; p < P; p++) { displs[p] = s; s += counts[p]; } }
    MPI_Gatherv(dist, mycount, MPI_INT32_T, all, counts, displs, MPI_INT32_T, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        print_result("mpi_c", P, n, m, src, all, t_bfs, t_read);
        write_dist(out, all, n);
        free(counts); free(displs); free(all);
    }
    free(dist); free(frontier); free(next); free(sbuf); free(rbuf);
    free(scount); free(sdispl); free(rcount); free(rdispl); free(fillpos);
    free_csr(&g);
    MPI_Finalize();
    return 0;
}
