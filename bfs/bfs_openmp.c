// bfs_openmp.c - BFS на OpenMP (вариант 34)
#include <omp.h>
#include "graph.h"

#define LOCAL_BUF 4096

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "Использование: %s graph.bin T [src] [out]\n", argv[0]); return 1; }
    int T = atoi(argv[2]);
    int64_t src = argc > 3 ? atoll(argv[3]) : 0;
    const char *out = argc > 4 ? argv[4] : NULL;
    omp_set_num_threads(T);

    double t0 = omp_get_wtime();
    int64_t n, m; int32_t *edges;
    read_edges(argv[1], &n, &m, &edges);
    csr_t g = build_csr(n, m, edges, 0, n);
    free(edges);
    double t_read = omp_get_wtime() - t0;

    int32_t *dist = (int32_t *)malloc(sizeof(int32_t) * n);
    int32_t *frontier = (int32_t *)malloc(sizeof(int32_t) * n);
    int32_t *next = (int32_t *)malloc(sizeof(int32_t) * n);

    double t1 = omp_get_wtime();
    #pragma omp parallel for schedule(static)
    for (int64_t v = 0; v < n; v++) dist[v] = -1;

    dist[src] = 0;
    frontier[0] = (int32_t)src;
    int64_t fsize = 1, nsize = 0;
    int32_t level = 0;

// уровень за уровнем
    while (fsize > 0) {
        nsize = 0;
        #pragma omp parallel
        {
            int32_t buf[LOCAL_BUF];
            int cnt = 0;
            #pragma omp for schedule(dynamic, 64)
            for (int64_t i = 0; i < fsize; i++) {
                int32_t u = frontier[i];
                for (int64_t k = g.off[u]; k < g.off[u + 1]; k++) {
                    int32_t v = g.adj[k];
// CAS: вершину помечает только один поток
                    if (__atomic_load_n(&dist[v], __ATOMIC_RELAXED) < 0 &&
                        __sync_bool_compare_and_swap(&dist[v], -1, level + 1)) {
                        buf[cnt++] = v;
                        if (cnt == LOCAL_BUF) {
                            int64_t p = __atomic_fetch_add(&nsize, cnt, __ATOMIC_RELAXED);
                            memcpy(next + p, buf, sizeof(int32_t) * cnt);
                            cnt = 0;
                        }
                    }
                }
            }
            if (cnt > 0) {
                int64_t p = __atomic_fetch_add(&nsize, cnt, __ATOMIC_RELAXED);
                memcpy(next + p, buf, sizeof(int32_t) * cnt);
            }
        }
        int32_t *tmp = frontier; frontier = next; next = tmp;
        fsize = nsize;
        level++;
    }
    double t_bfs = omp_get_wtime() - t1;

    print_result("openmp", T, n, m, src, dist, t_bfs, t_read);
    write_dist(out, dist, n);
    free(dist); free(frontier); free(next); free_csr(&g);
    return 0;
}
