#!/usr/bin/env python3
# make_tests.py - создаёт тестовые графы и ответы
import os
import random
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from bfs_ref import bfs, write_dist, write_graph


def tests():
    yield "01_single_edge", 2, [(0, 1)], 0
    yield "02_path", 500, [(i, i + 1) for i in range(499)], 0
    yield "03_star", 1000, [(0, i) for i in range(1, 1000)], 0
    yield "04_cycle", 501, [(i, (i + 1) % 501) for i in range(501)], 0
    yield "05_complete", 60, [(i, j) for i in range(60) for j in range(i + 1, 60)], 7
    yield "06_disconnected", 100, [(i, i + 1) for i in range(49)] + [(i, i + 1) for i in range(60, 99)], 0
    w = 30
    grid = [(r * w + c, r * w + c + 1) for r in range(w) for c in range(w - 1)]
    grid += [(r * w + c, (r + 1) * w + c) for r in range(w - 1) for c in range(w)]
    yield "07_grid", w * w, grid, 0
    yield "08_multi_edges", 10, [(0, 1), (0, 1), (1, 2), (2, 2), (2, 3), (3, 0), (4, 5), (5, 4), (3, 4)], 0
    rnd = random.Random(12345)
    yield "09_random_small", 1000, [(rnd.randrange(1000), rnd.randrange(1000)) for _ in range(3000)], 0
    yield "10_random_mid", 20000, [(rnd.randrange(20000), rnd.randrange(20000)) for _ in range(80000)], 777
    yield "11_tree", 2 ** 13 - 1, [((i - 1) // 2, i) for i in range(1, 2 ** 13 - 1)], 0


def main():
    with open("tests.txt", "w") as lst:
        for name, n, edges, src in tests():
            write_graph(f"{name}.bin", n, edges)
            dist = bfs(n, edges, src)
            write_dist(f"{name}.ans", dist)
            lst.write(f"{name} {src}\n")
            reached = sum(d >= 0 for d in dist)
            print(f"{name:18s} n={n:6d} m={len(edges):6d} src={src:4d} "
                  f"достижимо={reached:6d} уровней={max(dist)}")


if __name__ == "__main__":
    main()
