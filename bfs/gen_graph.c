// gen_graph.c - генератор случайного связного графа
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint64_t state;
static uint64_t xorshift64(void) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

int main(int argc, char **argv) {
    if (argc < 5) {
        fprintf(stderr, "Использование: %s <n> <степень> <seed> <файл>\n", argv[0]);
        return 1;
    }
    int64_t n = atoll(argv[1]);
    int64_t deg = atoll(argv[2]);
    state = 88172645463325252ULL ^ (uint64_t)atoll(argv[3]);
    if (n < 2 || deg < 2) { fprintf(stderr, "n >= 2, степень >= 2\n"); return 1; }

    int64_t m = n * deg / 2;
    FILE *f = fopen(argv[4], "wb");
    if (!f) { perror("fopen"); return 1; }
    fwrite(&n, sizeof n, 1, f);
    fwrite(&m, sizeof m, 1, f);

    int32_t e[2];
    for (int64_t i = 0; i < n; i++) {
        e[0] = (int32_t)i; e[1] = (int32_t)((i + 1) % n);
        fwrite(e, sizeof(int32_t), 2, f);
    }
    for (int64_t i = n; i < m; i++) {
        int32_t u, v;
        do {
            u = (int32_t)(xorshift64() % n);
            v = (int32_t)(xorshift64() % n);
        } while (u == v);
        e[0] = u; e[1] = v;
        fwrite(e, sizeof(int32_t), 2, f);
    }
    fclose(f);
    printf("Граф: n=%lld вершин, m=%lld рёбер, файл %s (%.1f МБ)\n", (long long)n,
           (long long)m, argv[4], (16.0 + 8.0 * m) / 1048576.0);
    return 0;
}
