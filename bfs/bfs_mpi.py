#!/usr/bin/env python3
# bfs_mpi.py - BFS на Python + MPI (mpi4py, numpy)
import sys

import numpy as np
from mpi4py import MPI


def read_graph(path):
    with open(path, "rb") as f:
        n, m = np.fromfile(f, dtype=np.int64, count=2)
        edges = np.fromfile(f, dtype=np.int32, count=2 * int(m))
    return int(n), int(m), edges


def build_local_csr(edges, lo, hi):
    parts_src, parts_dst = [], []
    step = 1 << 22
    for s in range(0, len(edges) // 2, step):
        u = edges[2 * s:2 * (s + step):2]
        v = edges[2 * s + 1:2 * (s + step):2]
        for a, b in ((u, v), (v, u)):
            mask = (a >= lo) & (a < hi)
            parts_src.append((a[mask] - lo).astype(np.int32))
            parts_dst.append(b[mask])
    src = np.concatenate(parts_src) if parts_src else np.empty(0, np.int32)
    dst = np.concatenate(parts_dst) if parts_dst else np.empty(0, np.int32)
    del parts_src, parts_dst
    order = np.argsort(src, kind="stable")
    adj = dst[order]
    off = np.zeros(hi - lo + 1, dtype=np.int64)
    np.cumsum(np.bincount(src, minlength=hi - lo), out=off[1:])
    return off, adj


def neighbours(off, adj, f_local):
    starts, ends = off[f_local], off[f_local + 1]
    lens = ends - starts
    total = int(lens.sum())
    if total == 0:
        return np.empty(0, dtype=np.int32)
    shift = np.repeat(starts - (np.cumsum(lens) - lens), lens)
    return adj[np.arange(total, dtype=np.int64) + shift]


def main():
    comm = MPI.COMM_WORLD
    rank, P = comm.Get_rank(), comm.Get_size()
    if len(sys.argv) < 2:
        if rank == 0:
            print("Использование: mpirun -np P python3 bfs_mpi.py graph.bin [src] [out]")
        return
    source = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    out = sys.argv[3] if len(sys.argv) > 3 else None

    t0 = MPI.Wtime()
    hdr = np.zeros(2, dtype=np.int64)
    if rank == 0:
        n, m, edges = read_graph(sys.argv[1])
        hdr[:] = (n, m)
    comm.Bcast(hdr, root=0)
    n, m = int(hdr[0]), int(hdr[1])
    if rank != 0:
        edges = np.empty(2 * m, dtype=np.int32)
    comm.Bcast(edges, root=0)

    B = (n + P - 1) // P
    lo = min(rank * B, n)
    hi = min(lo + B, n)
    off, adj = build_local_csr(edges, lo, hi)
    del edges
    t_read = MPI.Wtime() - t0

    comm.Barrier()
    t1 = MPI.Wtime()

    dist = np.full(hi - lo, -1, dtype=np.int32)
    frontier = np.empty(0, dtype=np.int64)
    if lo <= source < hi:
        dist[source - lo] = 0
        frontier = np.array([source - lo], dtype=np.int64)
    level = 0
    scount = np.zeros(P, dtype=np.int32)
    rcount = np.zeros(P, dtype=np.int32)

    while True:
# 1) соседи фронта
        nb = np.unique(neighbours(off, adj, frontier)).astype(np.int32)
        scount[:] = np.bincount(nb // B, minlength=P)
        sdispl = np.zeros(P, dtype=np.int32)
        np.cumsum(scount[:-1], out=sdispl[1:])


# 2) обмен
        comm.Alltoall(scount, rcount)
        rdispl = np.zeros(P, dtype=np.int32)
        np.cumsum(rcount[:-1], out=rdispl[1:])
        recv = np.empty(int(rcount.sum()), dtype=np.int32)
        comm.Alltoallv([nb, (scount, sdispl), MPI.INT32_T],
                       [recv, (rcount, rdispl), MPI.INT32_T])


# 3) помечаем свои вершины
        loc = np.unique(recv.astype(np.int64) - lo)
        new = loc[dist[loc] < 0]
        dist[new] = level + 1
        frontier = new
        level += 1


# 4) конец
        if comm.allreduce(len(new), op=MPI.SUM) == 0:
            break

    comm.Barrier()
    t_bfs = MPI.Wtime() - t1

    counts = comm.gather(hi - lo, root=0)
    full = np.empty(n, dtype=np.int32) if rank == 0 else None
    if rank == 0:
        displs = np.zeros(P, dtype=np.int64)
        np.cumsum(counts[:-1], out=displs[1:])
        comm.Gatherv(dist, [full, (counts, displs), MPI.INT32_T], root=0)
    else:
        comm.Gatherv(dist, None, root=0)

    if rank == 0:
        reached = full >= 0
        print(f"RESULT impl=mpi_py p={P} n={n} m={m} src={source} "
              f"reached={int(reached.sum())} levels={int(full.max())} "
              f"checksum={int(full[reached].sum(dtype=np.int64))} "
              f"read={t_read:.4f} time={t_bfs:.6f}", flush=True)
        if out:
            full.tofile(out)


if __name__ == "__main__":
    main()
