# Parallel maze generator

Generates perfect mazes in parallel, twice. An OpenMP version for shared memory
and an MPI version for distributed memory. The grid is cut into horizontal
strips, each worker carves its strip with an iterative randomized DFS, and one
wall per border joins the strips into a single perfect maze. The carving is
embarrassingly parallel, and in the MPI version even the join needs no
communication, because both sides of a border derive the same opening column
from the shared seed. A run with one worker is the sequential baseline, so two
binaries cover the whole scaling study.

    src/        maze.c, maze.h            carving + printing (no parallel code)
                maze_omp.c, maze_mpi.c    the two drivers
    scripts/    strong.sh, weak.sh        scaling sweeps
                multinode.sh, nodesweep.sh  same ranks on more and more nodes
                common.sh                 shared helper
                job_omp.pbs, job_mpi.pbs, job_mpi_nodes.pbs  cluster jobs
    results/    raw timing logs
    plots/      summary CSVs behind the report figures

## Build and run

    make    # ./maze (OpenMP) and ./maze_mpi (MPI)

On macOS the default cc has no OpenMP, so after `brew install libomp open-mpi`
build with `make CC=gcc-14 MPICC=/opt/homebrew/opt/open-mpi/bin/mpicc`.

    OMP_NUM_THREADS=4 ./maze 30 15 7 p    # trailing p prints the maze
    mpirun -np 4 ./maze_mpi 4000 4000

Sizes are in cells and the seed makes runs reproducible. The time lands on
stderr as `width height workers seconds`. The exact maze depends on the seed
*and* the worker count, since the worker count sets the strips.

## Scaling sweeps

    RUNS=7 WORKERS="1 2 4 8 16 32 64" ./scripts/strong.sh 16000 16000
    RUNS=7 WORKERS="1 2 4 8 16 32 64" ./scripts/weak.sh   8000  2000

Each setting runs `RUNS` times and is reported as mean and sample std.
`VERSIONS` picks the builds (`omp`, `mpi`) and `MPIFLAGS` passes extra mpirun
flags. On a laptop with fewer cores than ranks add `MPIFLAGS=--oversubscribe`,
but don't trust oversubscribed numbers. The real 64+ core results come from
the cluster.

## On the cluster (UniTN hpc3)

Time only on compute nodes, never on the login node. Once, before the
many-node job, allow node-to-node ssh, otherwise the launcher dies with
"Host key verification failed" between racks:

    # in ~/.ssh/config on the cluster
    Host hpc3-*
        StrictHostKeyChecking accept-new

Then:

    scp -r maze-generator USER@hpc3-login.unitn.it:~/
    ssh USER@hpc3-login.unitn.it
    cd ~/maze-generator
    qsub scripts/job_omp.pbs        # OpenMP, 1 node, 1..64 threads
    qsub scripts/job_mpi.pbs        # MPI, 2 nodes, 1..128 ranks
    qsub scripts/job_mpi_nodes.pbs  # MPI, 16 nodes x 16 ranks, past ten nodes
    qstat -tu $USER                 # Q queued, R running

Results land in `results/maze_*.o`, errors and failed-run dumps in the
matching `.e`. The jobs load `foss/2023a` (GCC 12.3.0 + OpenMPI 4.1.5); edit
the `module load` line if your versions differ. Nodes have 64 cores.

The many-node job takes 16 cores per node so that 16 nodes stay schedulable.
It probes every node and drops dead ones, hands each mpirun a hostfile with
exactly the nodes it needs (a bigger hostfile makes ORTE trip over unused
nodes), disables ssh tree spawn, and builds with `-mtune=native` because the
allocation mixes CPU models.

by Burak Can Arikan
