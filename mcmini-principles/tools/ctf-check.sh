#!/usr/bin/env bash
# ctf-check.sh -- INSTRUCTOR/GRADER: replay a submitted trace sequence under
# McMini and check that it really reproduces the claimed failure (and flag).
#
# Usage:
#   ctf-check.sh [-c] [-m N] <binary> '<traceSeq>' <expect> [program args...]
#
#   <expect>  deadlock | assert | segv | race | FLAG{...} | any extended regex
#   -c        pass --continue-after-data-race (Level 4/5 instrumented builds)
#   -m N      pass -m N
#
# Examples:
#   ctf-check.sh level1-mutex/1.2-split-personality '0, 0, 0, 0, 1, 2, 2, 2, 1' 'FLAG{L1.2-f406a938}'
#   ctf-check.sh level2-semaphores-deadlock/2.5-bank-run '<seq>' deadlock
#
# Environment: MCMINI (default: mcmini), TIMEOUT seconds (default 120).
# Exit status 0 means PASS.
#
# NOTE: McMini's exact wording for assertion failures, segfaults and data
# races may differ between versions.  The patterns below are deliberately
# loose; on FAIL the script prints McMini's output so that you can adjust them.
set -u
MCMINI=${MCMINI:-mcmini}
extra=()
while getopts "cm:" opt; do
  case $opt in
    c) extra+=(--continue-after-data-race) ;;
    m) extra+=(-m "$OPTARG") ;;
    *) echo "usage: $0 [-c] [-m N] binary 'traceSeq' expect [args...]"; exit 2 ;;
  esac
done
shift $((OPTIND - 1))
if [ $# -lt 3 ]; then
  echo "usage: $0 [-c] [-m N] binary 'traceSeq' expect [args...]"; exit 2
fi
bin=$1; seq=$2; expect=$3; shift 3

fixed=0
case "$expect" in
  deadlock) pat='DEADLOCK' ;;
  assert)   pat='invariant violated|[Aa]ssert|ABORT|SIGABRT' ;;
  segv)     pat='SEGV|[Ss]egmentation|segfault' ;;
  race)     pat='[Dd]ata [Rr]ace|DATA RACE|READ \(|WRITE \(' ;;
  FLAG\{*)  pat=$expect; fixed=1 ;;
  *)        pat=$expect ;;
esac

# -t 0 together with -t <traceSeq> replays exactly that one schedule.
# (No -q: we need the target's stdout to see the flag.)
out=$(timeout "${TIMEOUT:-120}" "$MCMINI" "${extra[@]}" -t 0 -t "$seq" "$bin" "$@" 2>&1)
if { [ $fixed = 1 ] && grep -Fq -- "$pat" <<<"$out"; } ||
   { [ $fixed = 0 ] && grep -Eq -- "$pat" <<<"$out"; }; then
  echo "PASS  $bin  [$expect]"
  exit 0
fi
echo "FAIL  $bin  [$expect]  -- last 40 lines of McMini output:"
tail -n 40 <<<"$out"
exit 1
