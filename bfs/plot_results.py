#!/usr/bin/env python3
# plot_results.py - таблица и графики по results.csv
import csv
import os
import sys
from collections import defaultdict

NAMES = {"pthreads": "C + pthreads", "openmp": "C + OpenMP",
         "mpi_c": "C + MPI", "mpi_py": "Python + MPI"}


def load(path):
    best = defaultdict(lambda: float("inf"))
    with open(path) as f:
        for row in csv.DictReader(f):
            key = (row["impl"], int(row["p"]))
            best[key] = min(best[key], float(row["time"]))
            size = (row["n"], row["m"])
    return best, size


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "results.csv"
    best, (n, m) = load(path)
    t_seq = best.get(("seq", 1))
    impls = [i for i in NAMES if any(k[0] == i for k in best)]

    lines = [f"Граф: n = {int(n):,} вершин, m = {int(m):,} рёбер. "
             f"Время - минимум из повторов, только сам обход (без чтения файла).", ""]
    if t_seq:
        lines.append(f"Последовательная версия `bfs_seq`: **{t_seq:.4f} с**.\n")
    lines.append("| Реализация | p | Время, с | S = T_seq/T(p) | S1 = T(1)/T(p) | E = S1/p |")
    lines.append("|---|---:|---:|---:|---:|---:|")
    series = {}
    for impl in impls:
        ps = sorted(p for (i, p) in best if i == impl)
        t1 = best.get((impl, 1), best[(impl, ps[0])])
        rows = []
        for p in ps:
            t = best[(impl, p)]
            s = t_seq / t if t_seq else float("nan")
            s1 = t1 / t
            rows.append((p, t, s, s1, s1 / p))
            lines.append(f"| {NAMES[impl]} | {p} | {t:.4f} | {s:.2f} | {s1:.2f} | {s1 / p:.2f} |")
        series[impl] = rows

    lines.append("")
    for impl, rows in series.items():
        p, t, s, s1, e = max(rows, key=lambda r: r[3])
        lines.append(f"- {NAMES[impl]}: максимальное ускорение S1 = {s1:.2f} при p = {p} "
                     f"(время {t:.4f} с, эффективность {e:.2f}).")
    table = "\n".join(lines) + "\n"

    with open("results.md", "w", encoding="utf-8") as f:
        f.write(table)
    for rp in ("REPORT.md", "../REPORT.md"):
        if not os.path.exists(rp):
            continue
        rep = open(rp, encoding="utf-8").read()
        a, b = "<!-- RESULTS -->", "<!-- /RESULTS -->"
        if a in rep and b in rep:
            rep = rep[:rep.index(a) + len(a)] + "\n" + table + rep[rep.index(b):]
            open(rp, "w", encoding="utf-8").write(rep)
            print("Таблица вставлена в", rp)
        break
    print(table)

    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib не найден - графики можно построить на своём компьютере.")
        return
    os.makedirs("plots", exist_ok=True)
    plots = [("time.png", "Время обхода, с", 1, True),
             ("speedup.png", "Ускорение S1 = T(1)/T(p)", 3, False),
             ("efficiency.png", "Эффективность E = S1/p", 4, False)]
    for fname, title, col, logy in plots:
        fig, ax = plt.subplots(figsize=(7, 4.5))
        for impl, rows in series.items():
            ax.plot([r[0] for r in rows], [r[col] for r in rows], marker="o", label=NAMES[impl])
        if col == 3:
            pmax = max(r[0] for rows in series.values() for r in rows)
            ax.plot([1, pmax], [1, pmax], "k--", lw=0.8, label="идеальное")
        if logy:
            ax.set_yscale("log")
        ax.set_xlabel("Число потоков / процессов p")
        ax.set_title(title)
        ax.grid(alpha=0.3)
        ax.legend()
        fig.tight_layout()
        fig.savefig(os.path.join("plots", fname), dpi=130)
        plt.close(fig)
    print("Графики сохранены в plots/")


if __name__ == "__main__":
    main()
