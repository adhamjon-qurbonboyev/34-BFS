#!/bin/bash
N=${N:-10000000}          # число вершин графа (размер задачи)
DEG=${DEG:-16}            # средняя степень вершины, m = N*DEG/2
SEED=${SEED:-1}           # зерно генератора
NP=${NP:-$SLURM_NTASKS}   # число MPI-процессов (по умолчанию - все из salloc)
NP=${NP:-56}
GRAPH=graph_${N}.bin

if [ -z "$SLURM_JOB_ID" ]; then
    echo "Ошибка: запустите внутри salloc (иначе вычисления пойдут на login-узле)."
    exit 1
fi
echo "Аллокация $SLURM_JOB_ID: узлы $SLURM_JOB_NODELIST, процессов NP=$NP"
echo "Распределение процессов по узлам:"
mpirun -np "$NP" hostname | sort | uniq -c

if [ ! -f "$GRAPH" ]; then
    echo "Генерация графа N=$N DEG=$DEG (на вычислительном узле через srun)..."
    srun -N 1 -n 1 ./gen_graph "$N" "$DEG" "$SEED" "$GRAPH"
fi
ls -lh "$GRAPH"

echo "--- последовательная версия (1 процесс на узле, для сравнения)"
srun -N 1 -n 1 ./bfs_seq "$GRAPH"
echo "--- C + MPI, $NP процессов на 2 узлах"
mpirun -np "$NP" ./bfs_mpi "$GRAPH"
echo "--- Python + MPI, $NP процессов на 2 узлах"
mpirun -np "$NP" python3 bfs_mpi.py "$GRAPH"
