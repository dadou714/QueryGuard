#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "Usage: $0 <workflow-name>"
  echo "Example: $0 unsafe_missing_approval"
  exit 1
fi

name="$1"
root="$(cd "$(dirname "$0")" && pwd)"
workflow="$root/workflows/${name}.c"
harness="$root/harnesses/harness_${name}.c"
run_id="$(date +%Y%m%d_%H%M%S)"
outdir="$root/klee-out/${name}_${run_id}"
builddir="$root/build/${name}"
klee_include="${KLEE_INCLUDE:-/home/klee/klee_src/include}"

if [[ ! -f "$workflow" || ! -f "$harness" ]]; then
  echo "Unknown workflow: $name"
  exit 1
fi

mkdir -p "$builddir" "$root/klee-out"

# Omit -g: this KLEE/LLVM 13 image rejects debug metadata on some
# compiler-generated memcpy calls for structs passed by value.
clang -I "$klee_include" -I "$root/src" -emit-llvm -c -O0 \
  "$root/src/queryguard_policy.c" -o "$builddir/policy.bc"
clang -I "$klee_include" -I "$root/src" -emit-llvm -c -O0 \
  "$root/src/kql_recognizer.c" -o "$builddir/recognizer.bc"
clang -I "$klee_include" -I "$root/src" -emit-llvm -c -O0 \
  "$workflow" -o "$builddir/workflow.bc"
clang -I "$klee_include" -I "$root/src" -emit-llvm -c -O0 \
  "$harness" -o "$builddir/harness.bc"

llvm-link "$builddir/policy.bc" "$builddir/recognizer.bc" \
  "$builddir/workflow.bc" "$builddir/harness.bc" \
  -o "$builddir/${name}.bc"

klee --output-dir="$outdir" "$builddir/${name}.bc"

echo
echo "Finished. Results: $outdir"
find "$outdir" -maxdepth 1 -name '*.assert.err' -o -name '*.ktest'
