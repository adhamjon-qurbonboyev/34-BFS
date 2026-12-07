# Параллельный BFS на суперкомпьютере (вариант 34)

Курбонбоев Адхамжон Азизбек угли, гр. 5140201/60302, СПбПУ, ИКНК.
Дисциплина «Параллельное программирование на суперкомпьютерных системах» (преп. Лукашин А. А.).

Обход графа в ширину (BFS), реализованный четырьмя способами:

| | Технология | Файл |
|---|---|---|
| a | C + Linux pthreads | [`bfs/bfs_pthreads.c`](bfs/bfs_pthreads.c) |
| b | C + MPI | [`bfs/bfs_mpi.c`](bfs/bfs_mpi.c) |
| c | Python + MPI (mpi4py, numpy) | [`bfs/bfs_mpi.py`](bfs/bfs_mpi.py) |
| d | C + OpenMP | [`bfs/bfs_openmp.c`](bfs/bfs_openmp.c) |

Подробный отчёт с результатами: [REPORT.md](REPORT.md).

Скринкаст (запуск всех 4 реализаций на суперкомпьютере): https://drive.google.com/file/d/1oOYJn7EITAGGWGoFCybOLg7HZZ-hp5b4/view?usp=sharing

Лучшие результаты на графе из 4·10⁶ вершин: OpenMP, 48 потоков — 0,039 с;
C + MPI, 112 процессов (4 узла) — 0,046 с; последовательная версия — 0,57 с.

## Структура

```
intro/                 вводная лабораторная (матрица в JSON: транспонирование, det, A*A)
bfs/graph.h            общий код: чтение графа, CSR, вывод результата
bfs/gen_graph.c        генератор случайного связного графа (размер задаётся аргументом)
bfs/bfs_seq.c          последовательный BFS — база для ускорения
bfs/bfs_pthreads.c     a. pthreads
bfs/bfs_mpi.c          b. MPI (C)
bfs/bfs_mpi.py         c. MPI (Python)
bfs/bfs_openmp.c       d. OpenMP
bfs/bfs_ref.py         эталонная модель на чистом Python
bfs/tests/make_tests.py  набор тестовых графов с ответами
bfs/run_tests.sh       проверка всех реализаций против эталона
bfs/run_2nodes.sh      запуск MPI на 2 узлах (по умолчанию граф 10^7 вершин)
bfs/job_2nodes.sbatch  то же в пакетном режиме (sbatch)
bfs/job_scaling_mpi.sbatch  замеры MPI 1..112 процессов на 4 узлах (sbatch)
bfs/scaling_*.sh       замеры: потоки 1..48, процессы 1..112
bfs/plot_results.py    таблица ускорения/эффективности и графики
```

## Сборка (на суперкомпьютере СПбПУ)

```bash
git clone https://github.com/adhamjon-qurbonboyev/34-BFS.git
cd 34-BFS/bfs
chmod +x *.sh                    # права на запуск скриптов
module load compiler/gcc/11 mpi/openmpi/4.1.6/gcc/11 python/3.10
make
```

## Проверка корректности

```bash
salloc -N 1 -n 8 -p tornado-k40 -t 00:30:00
ssh <узел>                       # вычисления — только на выделенном узле
cd ~/34-BFS/bfs && module load ...  # те же модули
cd tests && python3 make_tests.py && cd ..
./run_tests.sh                   # "Итого: пройдено 187, ошибок 0"
```

## Запуск на 2 узлах, граф 10 000 000 вершин

```bash
salloc -N 2 --ntasks-per-node=28 -p tornado-k40 -t 00:30:00
cd ~/34-BFS/bfs
./run_2nodes.sh                  # 56 процессов: 28 на каждом из 2 узлов
```

Параметры задаются переменными окружения:

| Что изменить | Команда |
|---|---|
| размер графа | `N=20000000 ./run_2nodes.sh` |
| средняя степень вершины | `N=10000000 DEG=8 ./run_2nodes.sh` |
| число процессов | `NP=28 ./run_2nodes.sh` |
| число узлов | в `salloc`: `-N 3 --ntasks-per-node=28` (тогда 84 процесса) |

Вручную то же самое:

```bash
srun -N 1 -n 1 ./gen_graph 10000000 16 1 graph_10000000.bin   # n, степень, seed, файл
mpirun -np 56 hostname | sort | uniq -c                        # 28 + 28 на двух узлах
mpirun -np 56 ./bfs_mpi graph_10000000.bin
mpirun -np 56 python3 bfs_mpi.py graph_10000000.bin
```

Каждая программа печатает строку
`RESULT impl=... p=... n=... m=... reached=... levels=... checksum=... time=...`;
у всех реализаций `reached`, `levels`, `checksum` должны совпадать.

## Формат графа

Бинарный файл: `int64 n`, `int64 m`, затем `m` пар `int32 (u, v)` — неориентированные рёбра.
В памяти граф хранится в формате CSR: соседи вершины `v` — `adj[off[v] .. off[v+1]-1]`.
