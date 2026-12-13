#!/bin/sh
# Run every host test and stop at the first failure, so the exit status is a
# failure and not the last test's.
set -eu

cd "$(dirname "$0")/.."

for t in components/*/test/host/run.sh; do
    echo "== $t"
    sh "$t"
done
