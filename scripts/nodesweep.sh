#!/bin/sh
# Same maze and same total ranks, spread over more and more nodes: extends the
# 1-vs-2-node placement test of multinode.sh past ten nodes. Ranks-per-node
# come from per-config hostfiles with the default by-slot mapping (see
# multinode.sh for why not --bind-to/--map-by ppr). Nodes come from $NODELIST
# (a file of known-good node names, one per line, written by
# job_mpi_nodes.pbs) or else from $PBS_NODEFILE; configs that need more nodes
# than are available are skipped.
#   RUNS=7 ./scripts/nodesweep.sh 16000 16000
. "$(dirname "$0")/common.sh"
W="${1:-16000}"; H="${2:-16000}"

if [ -n "$NODELIST" ]; then
    NODES=$(cat "$NODELIST")
else
    [ -n "$PBS_NODEFILE" ] || { echo "nodesweep.sh: no \$NODELIST or \$PBS_NODEFILE (cluster only)" >&2; exit 1; }
    NODES=$(sort -u "$PBS_NODEFILE")
fi
NNODES=$(printf '%s\n' "$NODES" | wc -l)
TMP="${TMPDIR:-/tmp}/ns.$$"

# cfg N S: hostfile using the first N available nodes, S slots each
cfg() { printf '%s\n' "$NODES" | head -n "$1" | awk -v s="$2" '{print $1, "slots="s}' > "$TMP"; echo "$TMP"; }
run() { measure "$1" -- $MPIRUN --hostfile "$3" -np "$2" "$MAZE_MPI" "$W" "$H" "$SEED"; }
avail() { [ "$NNODES" -ge "$1" ] && return 0; echo "(skipping configs needing $1 nodes, have $NNODES)"; return 1; }

echo "# node sweep  ${W}x${H}  runs=${RUNS}  (same ranks, varying #nodes)"
printf '%-8s %9s %9s %3s\n' config mean std n
avail 1  && run "16@1n"  16 "$(cfg 1 16)"     # 16 ranks packed on one node
avail 4  && run "16@4n"  16 "$(cfg 4 4)"      # 4 per node
avail 4  && run "64@4n"  64 "$(cfg 4 16)"     # 16 per node
avail 8  && run "64@8n"  64 "$(cfg 8 8)"      # 8 per node
avail 16 && run "16@16n" 16 "$(cfg 16 1)"     # 1 per node
avail 16 && run "64@16n" 64 "$(cfg 16 4)"     # 4 per node
rm -f "$TMP"
