// graph.h - общие функции: чтение графа, CSR, вывод результата
#ifndef GRAPH_H
#define GRAPH_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    int64_t n;
    int64_t lo, hi;
    int64_t *off;
    int32_t *adj;
} csr_t;

static inline void die(const char *msg) {
    fprintf(stderr, "Ошибка: %s\n", msg);
    exit(1);
}

static inline void read_edges(const char *path, int64_t *n, int64_t *m, int32_t **edges) {
    FILE *f = fopen(path, "rb");
    if (!f) die("не удалось открыть файл графа");
    if (fread(n, sizeof(int64_t), 1, f) != 1 || fread(m, sizeof(int64_t), 1, f) != 1)
        die("повреждён заголовок файла графа");
    *edges = (int32_t *)malloc(sizeof(int32_t) * 2 * (*m) + 1);
    if (!*edges) die("нет памяти под рёбра");
    if ((int64_t)fread(*edges, sizeof(int32_t), 2 * (*m), f) != 2 * (*m))
        die("файл графа обрезан");
    fclose(f);
}

static inline csr_t build_csr(int64_t n, int64_t m, const int32_t *e, int64_t lo, int64_t hi) {
    csr_t g;
    g.n = n; g.lo = lo; g.hi = hi;
    int64_t rows = hi - lo;
    g.off = (int64_t *)calloc(rows + 1, sizeof(int64_t));
    if (!g.off) die("нет памяти под CSR");

    for (int64_t i = 0; i < m; i++) {
        int64_t u = e[2 * i], v = e[2 * i + 1];
        if (u >= lo && u < hi) g.off[u - lo + 1]++;
        if (v >= lo && v < hi) g.off[v - lo + 1]++;
    }
    for (int64_t i = 0; i < rows; i++) g.off[i + 1] += g.off[i];

    g.adj = (int32_t *)malloc(sizeof(int32_t) * (g.off[rows] + 1));
    int64_t *pos = (int64_t *)malloc(sizeof(int64_t) * (rows + 1));
    if (!g.adj || !pos) die("нет памяти под CSR");
    memcpy(pos, g.off, sizeof(int64_t) * (rows + 1));

    for (int64_t i = 0; i < m; i++) {
        int32_t u = e[2 * i], v = e[2 * i + 1];
        if (u >= lo && u < hi) g.adj[pos[u - lo]++] = v;
        if (v >= lo && v < hi) g.adj[pos[v - lo]++] = u;
    }
    free(pos);
    return g;
}

static inline void free_csr(csr_t *g) { free(g->off); free(g->adj); }

static inline double wall_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static inline void print_result(const char *impl, int p, int64_t n, int64_t m, int64_t src,
                         const int32_t *dist, double t_bfs, double t_read) {
    int64_t reached = 0, checksum = 0;
    int32_t levels = 0;
    for (int64_t v = 0; v < n; v++) {
        if (dist[v] >= 0) {
            reached++;
            checksum += dist[v];
            if (dist[v] > levels) levels = dist[v];
        }
    }
    printf("RESULT impl=%s p=%d n=%lld m=%lld src=%lld reached=%lld levels=%d "
           "checksum=%lld read=%.4f time=%.6f\n",
           impl, p, (long long)n, (long long)m, (long long)src, (long long)reached,
           levels, (long long)checksum, t_read, t_bfs);
}

static inline void write_dist(const char *path, const int32_t *dist, int64_t n) {
    if (!path) return;
    FILE *f = fopen(path, "wb");
    if (!f) die("не удалось открыть выходной файл");
    fwrite(dist, sizeof(int32_t), n, f);
    fclose(f);
}

#endif
