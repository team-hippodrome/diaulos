#!/bin/bash
# run.sh route out [K=V...]
r=$1; o=$2; shift 2; a=(); for k in "$@"; do a+=(--port-env "$k"); done
cd "$(dirname "$0")/../.."; timeout 280 python3 tools/screen_diff/run.py $r $o --port-only --port-env PORT_BOOT_SCENE=debug:18 --port-env PORT_BOOT_SCENE_CHECK=0 "${a[@]}" > $o.out 2>&1; tail -1 $o.out
