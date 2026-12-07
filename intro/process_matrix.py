#!/usr/bin/env python3
# process_matrix.py - вводная лаба: транспонирование, det, A*A
import json
import socket
import sys


def transpose(a):
    return [list(col) for col in zip(*a)]


def matmul(a, b):
    bt = transpose(b)
    return [[sum(x * y for x, y in zip(row, col)) for col in bt] for row in a]


def determinant(a):
    m = [list(map(float, row)) for row in a]
    n = len(m)
    det = 1.0
    for k in range(n):
        p = max(range(k, n), key=lambda i: abs(m[i][k]))
        if abs(m[p][k]) < 1e-12:
            return 0.0
        if p != k:
            m[k], m[p] = m[p], m[k]
            det = -det
        det *= m[k][k]
        for i in range(k + 1, n):
            f = m[i][k] / m[k][k]
            for j in range(k, n):
                m[i][j] -= f * m[k][j]
    return det


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else "input.json"
    dst = sys.argv[2] if len(sys.argv) > 2 else "output.json"
    with open(src, encoding="utf-8") as f:
        a = json.load(f)["matrix"]

    result = {
        "host": socket.gethostname(),
        "input": a,
        "transposed": transpose(a),
        "determinant": round(determinant(a), 6),
        "A_times_A": matmul(a, a),
    }
    with open(dst, "w", encoding="utf-8") as f:
        json.dump(result, f, indent=2)

    print("Узел:", result["host"])
    print("A^T:", result["transposed"])
    print("det(A) =", result["determinant"])
    print("A*A:", result["A_times_A"])
    print("Результат записан в", dst)


if __name__ == "__main__":
    main()
