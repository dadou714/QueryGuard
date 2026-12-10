# KLEE report artifacts

`klee-results.md` is generated only after running `./run_all.sh` in the course
KLEE container. It contains actual `*.assert.err` reports and matching
`ktest-tool` output for every counterexample KLEE found.

Do not hand-edit `klee-results.md` for the final report. Re-run the script when
the code changes so that the report and the implementation remain aligned.
