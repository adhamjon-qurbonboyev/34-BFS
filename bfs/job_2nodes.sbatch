#!/bin/bash
#SBATCH --job-name=bfs2n
#SBATCH --nodes=2
#SBATCH --ntasks-per-node=28
#SBATCH --partition=tornado-k40
#SBATCH --time=00:30:00
#SBATCH --output=bfs2n-%j.out

module load compiler/gcc/11 mpi/openmpi/4.1.6/gcc/11 python/3.10
export OMPI_MCA_btl=^openib
cd "$SLURM_SUBMIT_DIR"
N=${N:-10000000} bash run_2nodes.sh 2>&1 | tee result_2nodes.txt
