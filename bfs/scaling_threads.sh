#!/bin/bash

GRAPH=${1:-graph.bin}
THREADS=${THREADS:-"1 2 4 8 12 16 20 24 28 32 40 48"}
REPEAT=${REPEAT:-3}
OUT=${OUT:-results.csv}
export OMP_PROC_BIND=close OMP_PLACES=cores

[ -f "$OUT" ] || echo "impl,p,time,n,m,host" > "$OUT"
log() {   # разбор строки RESULT -> CSV
    awk -v h="$(hostname)" '/^RESULT/ {
        for (i = 2; i <= NF; i++) { split($i, kv, "="); r[kv[1]] = kv[2] }
        printf "%s,%s,%s,%s,%s,%s\n", r["impl"], r["p"], r["time"], r["n"], r["m"], h }' | tee -a "$OUT"
}

echo "Узел: $(hostname), ядер: $(nproc), граф: $GRAPH"
for r in $(seq "$REPEAT"); do ./bfs_seq "$GRAPH" | log; done
for t in $THREADS; do
    for r in $(seq "$REPEAT"); do
        ./bfs_pthreads "$GRAPH" "$t" | log
        ./bfs_openmp   "$GRAPH" "$t" | log
    done
done
