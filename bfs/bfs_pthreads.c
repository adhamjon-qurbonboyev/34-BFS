// bfs_pthreads.c - BFS на pthreads (вариант 34)
#include <pthread.h>
#include "graph.h"

#define CHUNK 64
#define LOCAL_BUF 4096

static csr_t g;
static int T;
static int32_t *dist, *frontier, *next;
static int64_t fsize, nsize, next_chunk;
static int32_t level;
static int64_t source;
static pthread_barrier_t barrier;

static void flush(int32_t *buf, int cnt) {
    int64_t p = __atomic_fetch_add(&nsize, cnt, __ATOMIC_RELAXED);
    memcpy(next + p, buf, sizeof(int32_t) * cnt);
}

static void *worker(void *arg) {
    int id = (int)(intptr_t)arg;
    int32_t *buf = (int32_t *)malloc(sizeof(int32_t) * LOCAL_BUF);

    int64_t b = (g.n + T - 1) / T;
    int64_t lo = id * b, hi = lo + b < g.n ? lo + b : g.n;
    for (int64_t v = lo; v < hi; v++) dist[v] = -1;
    pthread_barrier_wait(&barrier);
    if (id == 0) dist[source] = 0;
    pthread_barrier_wait(&barrier);

// уровень за уровнем
    for (;;) {
        int cnt = 0;
        int64_t start;
        while ((start = __atomic_fetch_add(&next_chunk, CHUNK, __ATOMIC_RELAXED)) < fsize) {
            int64_t end = start + CHUNK < fsize ? start + CHUNK : fsize;
            for (int64_t i = start; i < end; i++) {
                int32_t u = frontier[i];
                for (int64_t k = g.off[u]; k < g.off[u + 1]; k++) {
                    int32_t v = g.adj[k];
// CAS: вершину помечает только один поток
                    if (__atomic_load_n(&dist[v], __ATOMIC_RELAXED) < 0 &&
                        __sync_bool_compare_and_swap(&dist[v], -1, level + 1)) {
                        buf[cnt++] = v;
                        if (cnt == LOCAL_BUF) { flush(buf, cnt); cnt = 0; }
                    }
                }
            }
        }
        if (cnt > 0) flush(buf, cnt);

// ждём всех, поток 0 меняет фронты местами
        pthread_barrier_wait(&barrier);
        if (id == 0) {
            int32_t *tmp = frontier; frontier = next; next = tmp;
            fsize = nsize; nsize = 0; next_chunk = 0; level++;
        }
        pthread_barrier_wait(&barrier);
        if (fsize == 0) break;
    }
    free(buf);
    return NULL;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "Использование: %s graph.bin T [src] [out]\n", argv[0]); return 1; }
    T = atoi(argv[2]);
    int64_t src = argc > 3 ? atoll(argv[3]) : 0;
    const char *out = argc > 4 ? argv[4] : NULL;
    if (T < 1) T = 1;

    double t0 = wall_time();
    int64_t n, m; int32_t *edges;
    read_edges(argv[1], &n, &m, &edges);
    g = build_csr(n, m, edges, 0, n);
    free(edges);
    double t_read = wall_time() - t0;

    dist = (int32_t *)malloc(sizeof(int32_t) * n);
    frontier = (int32_t *)malloc(sizeof(int32_t) * n);
    next = (int32_t *)malloc(sizeof(int32_t) * n);

    source = src;
    frontier[0] = (int32_t)src;
    fsize = 1; nsize = 0; next_chunk = 0; level = 0;

    pthread_barrier_init(&barrier, NULL, T);
    pthread_t *th = (pthread_t *)malloc(sizeof(pthread_t) * T);

    double t1 = wall_time();
    for (int i = 0; i < T; i++) pthread_create(&th[i], NULL, worker, (void *)(intptr_t)i);
    for (int i = 0; i < T; i++) pthread_join(th[i], NULL);
    double t_bfs = wall_time() - t1;

    print_result("pthreads", T, n, m, src, dist, t_bfs, t_read);
    write_dist(out, dist, n);
    pthread_barrier_destroy(&barrier);
    free(th); free(dist); free(frontier); free(next); free_csr(&g);
    return 0;
}
