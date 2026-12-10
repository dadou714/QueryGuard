#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")" && pwd)"

workflows=(
  kql_example_normalization
  unsafe_viewer_detailed_read
  unsafe_cross_tenant
  unsafe_missing_approval
  unsafe_self_approval
  unsafe_stale_approval
  unsafe_export_without_approval
  safe_summary_read
  safe_approved_sensitive_read
  safe_approved_export
)

for workflow in "${workflows[@]}"; do
  "$root/run_klee.sh" "$workflow"
done

python3 "$root/tools/summarize_klee_reports.py" \
  --klee-out "$root/klee-out" \
  --output "$root/reports/klee-results.md"

echo
echo "Wrote report: $root/reports/klee-results.md"
