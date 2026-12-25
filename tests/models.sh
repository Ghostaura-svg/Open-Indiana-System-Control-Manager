#!/bin/sh
set -eu
app=${1:-./build/oicc}
check(){
  expected=$1
  shift
  result=$("$app" --model "$@")
  echo "$result" | grep -F "$expected" >/dev/null || { echo "FAIL $*"; echo "$result"; exit 1; }
  echo "PASS  $*  $expected"
}
check 'Mean wait 5.50' 1
check 'Mean wait 4.00' 2
check 'Mean wait 5.00' 3
check 'Mean wait 5.25' 4
check 'Mean wait 3.75' 5
check '0..5  idle' 1 2 5 1 0
check '2..3  | P2' 5 3 0 6 2 2 1 0
check 'Faults 10' 6
check 'Faults 9' 7
check 'Faults 7' 8
check 'Faults 1' 7 1 5 5 5
check 'physical 2051' 9
check 'page fault' 9
check 'bounds fault' 10
check 'physical 4099' 10
check 'external fragmentation' 11
check 'Total free 533' 12
check 'external fragmentation' 13
check 'movement 640' 14
check 'movement 236' 15
check 'movement 331' 16
check 'movement 382' 17
check 'movement 299' 18
check 'movement 322' 19
check 'movement 0' 19 100 100 100
check 'DEADLOCK' 20
check 'No deadlock' 20 2 3 0
check 'SAFE: grant' 21
check 'UNSAFE' 21 4 3 3 0
check 'exceeds' 21 1 2 0 0
check 'unavailable' 21 0 4 0 0
check 'blocked P=1' 22
check 'blocked P=0 C=1' 22
check 'Active: R1 R2   waiting: W3 R4' 23
check 'All 5 finished' 24
check 'Counter 20000' 25
check 'reads 42' 26
check 'Queue removed' 27
for bad in '0' '28' '3 0 1 2 3' '8 0 1' '10 1' '14 0 200' '22 1 2' '24 1' '27 -1'; do
  if "$app" --model $bad >/dev/null 2>&1; then echo "Unexpected acceptance: $bad"; exit 1; fi
done
echo "PASS  invalid-input checks"
