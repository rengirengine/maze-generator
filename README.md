# Parallel maze generator

This project measures how maze generation scales as you add workers. The OpenMP build uses threads on one node. The MPI build uses ranks that can run across several nodes. A run with one thread or one rank gives the sequential baseline.

Each worker carves a horizontal strip of the grid using iterative randomized depth-first search. One opening in each shared border joins the strips into a perfect maze, with exactly one path between any two cells. Neighboring MPI ranks calculate the opening column from the same seed, so they can join their strips without exchanging messages.

## Build and run

Run `make` to build `maze` and `maze_mpi`. The first example prints a 30-by-15 maze using four threads and seed `7`. The second generates a 4000-by-4000 maze using four MPI ranks.

```sh
make
OMP_NUM_THREADS=4 ./maze 30 15 7 p
mpirun -np 4 ./maze_mpi 4000 4000
```

The trailing `p` prints the maze. Both programs write `width height workers seconds` to stderr. To reproduce a maze, use the same dimensions, seed, and worker count. The worker count determines where the strips meet.

On macOS with Homebrew and `gcc-14` installed, use this build command after installing the libraries.

```sh
brew install libomp open-mpi
make CC=gcc-14 MPICC="$(brew --prefix open-mpi)/bin/mpicc"
```

## Scaling runs

`strong.sh` keeps the grid size fixed as workers are added. `weak.sh` keeps the number of cells per worker fixed. These commands run each setting seven times and report the mean time and sample standard deviation.

```sh
export RUNS=7 WORKERS="1 2 4 8 16 32 64"
./scripts/strong.sh 16000 16000
./scripts/weak.sh 8000 2000
```

Set `VERSIONS=omp` or `VERSIONS=mpi` to select one build. `MPIFLAGS` passes options to `mpirun`. For a local test with more ranks than cores, set `MPIFLAGS=--oversubscribe`. Use cluster compute nodes for benchmark timings.

## UniTN hpc3

Copy the project to the login node and submit the jobs from the project directory.

```sh
scp -r maze-generator USER@hpc3-login.unitn.it:~/
ssh USER@hpc3-login.unitn.it
cd ~/maze-generator
```

The MPI launcher uses SSH between compute nodes. Before the first multi-node job, add these lines to `~/.ssh/config` on the cluster so SSH accepts new `hpc3-*` host keys.

```sshconfig
Host hpc3-*
    StrictHostKeyChecking accept-new
```

```sh
qsub scripts/job_omp.pbs        # 1 node, 1–64 threads
qsub scripts/job_mpi.pbs        # 2 nodes, 1–128 ranks
qsub scripts/job_mpi_nodes.pbs  # 16 nodes, 16 ranks per node
qstat -tu "$USER"               # Q = queued, R = running
```

The 16-node job requests 16 of each node’s 64 cores to make it easier to schedule. It skips unresponsive nodes and lists the hosts each `mpirun` will use, since unused hostfile entries can cause ORTE to fail. The job disables SSH tree spawning and builds with `-mtune=native` for the cluster’s mix of CPU models. All three jobs load `foss/2023a` (GCC 12.3.0 and Open MPI 4.1.5).

Raw timings go to `results/maze_*.o`. If a run fails, check the matching `.e` file. The CSVs used for the report figures are in `plots/`.
