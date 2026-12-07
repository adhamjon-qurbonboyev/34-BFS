#!/usr/bin/env python3
# bfs_ref.py - эталонная модель BFS на чистом Python
import struct
import sys
from collections import deque


def write_graph(path, n, edges):
    with open(path, "wb") as f:
        f.write(struct.pack("<qq", n, len(edges)))
        for u, v in edges:
            f.write(struct.pack("<ii", u, v))


def read_graph(path):
    with open(path, "rb") as f:
        n, m = struct.unpack("<qq", f.read(16))
        data = struct.unpack(f"<{2 * m}i", f.read(8 * m))
    return n, list(zip(data[0::2], data[1::2]))


def bfs(n, edges, source):
    adj = [[] for _ in range(n)]
    for u, v in edges:
        adj[u].append(v)
        adj[v].append(u)
    dist = [-1] * n
    dist[source] = 0
    q = deque([source])
    while q:
        u = q.popleft()
        for v in adj[u]:
            if dist[v] < 0:
                dist[v] = dist[u] + 1
                q.append(v)
    return dist


def write_dist(path, dist):
    with open(path, "wb") as f:
        f.write(struct.pack(f"<{len(dist)}i", *dist))


def main():
    path = sys.argv[1]
    source = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    n, edges = read_graph(path)
    dist = bfs(n, edges, source)
    reached = [d for d in dist if d >= 0]
    print(f"RESULT impl=ref p=1 n={n} m={len(edges)} src={source} reached={len(reached)} "
          f"levels={max(reached)} checksum={sum(reached)}")
    if len(sys.argv) > 3:
        write_dist(sys.argv[3], dist)


if __name__ == "__main__":
    main()
