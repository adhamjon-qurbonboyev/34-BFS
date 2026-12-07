#!/bin/bash

GRAPH=${1:-graph.bin}
PROCS=${PROCS:-"1 2 4 8 14 28 42 56 84 112"}
REPEAT=${REPEAT:-3}
OUT=${OUT:-results.csv}
MPIRUN=${MPIRUN:-"mpirun -np"}

[ -f "$OUT" ] || echo "impl,p,time,n,m,host" > "$OUT"
log() {
    awk -v h="${SLURM_JOB_NODELIST:-$(hostname)}" '/^RESULT/ {
        for (i = 2; i <= NF; i++) { split($i, kv, "="); r[kv[1]] = kv[2] }
        printf "%s,%s,%s,%s,%s,%s\n", r["impl"], r["p"], r["time"], r["n"], r["m"], h }' | tee -a "$OUT"
}

echo "Аллокация: ${SLURM_JOB_NODELIST:-нет}, граф: $GRAPH"
for p in $PROCS; do
    for r in $(seq "$REPEAT"); do
        $MPIRUN "$p" ./bfs_mpi "$GRAPH" | log
        $MPIRUN "$p" python3 bfs_mpi.py "$GRAPH" | log
    done
done
