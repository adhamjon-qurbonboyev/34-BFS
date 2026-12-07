#!/bin/bash
#SBATCH --job-name=bfs-scal
#SBATCH --nodes=4
#SBATCH --ntasks-per-node=28
#SBATCH --partition=tornado-k40
#SBATCH --time=01:00:00
#SBATCH --output=scaling-%j.out

module load compiler/gcc/11 mpi/openmpi/4.1.6/gcc/11 python/3.10
export OMPI_MCA_btl=^openib
cd "$SLURM_SUBMIT_DIR"
echo "Задача $SLURM_JOB_ID, узлы: $SLURM_JOB_NODELIST, скрипт работает на: $(hostname)"
mpirun -np "$SLURM_NTASKS" hostname | sort | uniq -c
[ -f graph.bin ] || srun -N 1 -n 1 ./gen_graph 4000000 16 1 graph.bin
bash scaling_mpi.sh graph.bin
python3 plot_results.py results.csv
