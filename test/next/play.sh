#!/bin/bash
# play.sh PLAN.lua [SECONDS] [debug|release]: runs the program in Pinesy.
#   PINESY_HARNESS  the folder of the pinesy harness
# The log and the snapshots are in build/play/<plan>/.
set -e
: "${PINESY_HARNESS:?is not set: the folder of the pinesy harness}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
kind=${3:-release}
export PB_PLAN=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
PB_SECONDS=${2:-40}
export PB_NEX=$root/build/$kind/Paperboy2.nex PB_MAP=$root/build/$kind/tmp/Paperboy2.map
name=$(basename "$1" .lua)
export PB_OUT=$root/build/play/$name
mkdir -p "$PB_OUT"; cp "$root"/original/*.dsk "$PB_OUT/pb.dsk"; export PB_DSK=$PB_OUT/pb.dsk
export PINESY_HARNESS_PROBE=$here/play.lua PINESY_HARNESS_RUNS=$PB_OUT/runs
sed "s/PB_SECONDS/$PB_SECONDS/" "$here/play.scn" > "$PB_OUT/$name.scn"
"$PINESY_HARNESS/run.py" "$PB_OUT/$name.scn" > "$PB_OUT/run.txt" 2>&1 || echo "the run failed: $PB_OUT/run.txt"
rm -f "$PB_OUT/pb.dsk"; cat "$PB_OUT/play.log"
