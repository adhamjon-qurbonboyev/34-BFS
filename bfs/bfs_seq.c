// bfs_seq.c - последовательный BFS
#include "graph.h"

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "Использование: %s graph.bin [src] [out]\n", argv[0]); return 1; }
    int64_t src = argc > 2 ? atoll(argv[2]) : 0;
    const char *out = argc > 3 ? argv[3] : NULL;

    double t0 = wall_time();
    int64_t n, m; int32_t *edges;
    read_edges(argv[1], &n, &m, &edges);
    csr_t g = build_csr(n, m, edges, 0, n);
    free(edges);
    double t_read = wall_time() - t0;

    int32_t *dist = (int32_t *)malloc(sizeof(int32_t) * n);
    int32_t *queue = (int32_t *)malloc(sizeof(int32_t) * n);

    double t1 = wall_time();
    for (int64_t v = 0; v < n; v++) dist[v] = -1;
    int64_t head = 0, tail = 0;
    dist[src] = 0;
    queue[tail++] = (int32_t)src;
// обычный BFS с очередью
    while (head < tail) {
        int32_t u = queue[head++];
        for (int64_t k = g.off[u]; k < g.off[u + 1]; k++) {
            int32_t v = g.adj[k];
            if (dist[v] < 0) {
                dist[v] = dist[u] + 1;
                queue[tail++] = v;
            }
        }
    }
    double t_bfs = wall_time() - t1;

    print_result("seq", 1, n, m, src, dist, t_bfs, t_read);
    write_dist(out, dist, n);
    free(dist); free(queue); free_csr(&g);
    return 0;
}
