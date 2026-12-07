#!/bin/bash
# run_tests.sh - проверка всех реализаций на тестах

MPIRUN=${MPIRUN:-"mpirun -np"}
THREADS=${THREADS:-"1 2 4 8"}
PROCS=${PROCS:-"1 2 3 4"}
cd "$(dirname "$0")"
pass=0; fail=0

check() {
    if cmp -s "$2" "$3"; then pass=$((pass+1)); printf "  OK    %s\n" "$1"
    else fail=$((fail+1)); printf "  FAIL  %s\n" "$1"; fi
    rm -f "$2"
}

while read -r -u 3 name src; do
    g=tests/$name.bin; ans=tests/$name.ans
    echo "== $name (источник $src)"
    ./bfs_seq "$g" "$src" out.tmp > /dev/null;                       check "seq" out.tmp "$ans"
    for t in $THREADS; do
        ./bfs_pthreads "$g" "$t" "$src" out.tmp > /dev/null;         check "pthreads T=$t" out.tmp "$ans"
        ./bfs_openmp   "$g" "$t" "$src" out.tmp > /dev/null;         check "openmp   T=$t" out.tmp "$ans"
    done
    for p in $PROCS; do
        $MPIRUN "$p" ./bfs_mpi "$g" "$src" out.tmp > /dev/null;      check "mpi_c    P=$p" out.tmp "$ans"
        $MPIRUN "$p" python3 bfs_mpi.py "$g" "$src" out.tmp > /dev/null; check "mpi_py   P=$p" out.tmp "$ans"
    done
done 3< tests/tests.txt

echo "Итого: пройдено $pass, ошибок $fail"
[ "$fail" -eq 0 ]
