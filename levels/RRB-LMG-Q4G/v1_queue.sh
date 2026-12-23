#!/bin/sh
# v1_queue.sh <route>...   the deleted first upload's families of plain codes (v1_code.py fam:<route>[:<lasts>]), one
# after another, each in the trial loop's shared-prefix mode with a stop at the first drop that has no Goomba 12 to
# 15 updates after it (this machine's kill window; warp_codes.md, "The first upload run in the game").
# For each family <route> (batch v1_<route>):
#   1. the trial file scratch_spring/t_v1_<route>.txt (written once);
#   2. the codes without a result yet run as one tree batch into runs/v1_<route>, then what is still missing the
#      ordinary way, twice at most: a queue that was cut off is simply started again;
#   3. a summary appended to scratch_spring/v1_summary.txt (v1_code.py passes);
#   4. every code that kills at four drops or more in a row run through all 60 drops, runs/v1_<route>_deep; a code that
#      kills at eight there raises a notification on this Mac.
# It stops before the next family if scratch_spring/v1_stop exists. JOBS (default 3), SLICE (default 256).
# Detached:  nohup sh levels/RRB-LMG-Q4G/v1_queue.sh S T ... >> extracted/levels/RRB-LMG-Q4G/scratch_spring/v1_queue.out 2>&1 &
cd "$(dirname "$0")/../.."
S=extracted/levels/RRB-LMG-Q4G/scratch_spring; R=extracted/levels/RRB-LMG-Q4G/runs; V=levels/RRB-LMG-Q4G/v1_code.py; W=levels/RRB-LMG-Q4G/warp_code.py
for v in "$@"; do
  if [ -e $S/v1_stop ]; then echo "$(date '+%F %T') $S/v1_stop is there: not starting $v"; break; fi
  name=v1_$(echo "$v" | tr ':,' '__')
  [ -s $S/t_$name.txt ] || python3 -I $V trials $S/t_$name.txt "fam:$v" || continue
  pass=0; start=$(date +%s)
  while [ $pass -lt 3 ]; do
    python3 -I $W missing $S/t_$name.txt $R/$name/trials.jsonl $S/t_${name}_todo.txt > /dev/null
    [ -s $S/t_${name}_todo.txt ] || break
    pass=$((pass + 1)); tree=LOCK_TRIAL_TREE=${SLICE:-256}; [ $pass -gt 1 ] && tree=LOCK_TRIAL_TREE_OFF=1
    echo "$(date '+%F %T') $name pass $pass: $(wc -l < $S/t_${name}_todo.txt | tr -d ' ') codes"
    env $tree LOCK_TRIAL_STOP_MISS=1 LOCK_TRIAL_STOP_WIN=12:15 MOD=title_mod_v1 SNAP=162:11100:50:48 BUILD=build/smm2_rrb5 \
      sh levels/RRB-LMG-Q4G/trials.sh $name $S/t_${name}_todo.txt ${JOBS:-3} 11540 > $S/$name.p$pass.out 2>&1
  done
  { echo "$(date '+%F %T') $v: $(( $(date +%s) - start )) s, $pass passes"
    python3 -I $V passes $R/$name/trials.jsonl --deep 4 --trials $S/t_$name.txt --out $S/t_${name}_deep.txt; } >> $S/v1_summary.txt 2>&1
  if [ -s $S/t_${name}_deep.txt ] && [ ! -s $R/${name}_deep/trials.jsonl ]; then
    MOD=title_mod_v1 SNAP=162:11100:50:340 BUILD=build/smm2_rrb5 sh levels/RRB-LMG-Q4G/trials.sh ${name}_deep $S/t_${name}_deep.txt ${JOBS:-3} 26200 > $S/${name}_deep.out 2>&1
    python3 -I $V passes $R/${name}_deep/trials.jsonl --alarm 8 >> $S/v1_summary.txt 2>&1
    if [ $? -eq 3 ]; then
      echo "*** $name: a code kills at eight drops or more in a row (see above) ***" >> $S/v1_summary.txt
      osascript -e "display notification \"A code of $name kills at eight drops or more: scratch_spring/v1_summary.txt\" with title \"RRB-LMG-Q4G, first upload\" sound name \"Glass\"" > /dev/null 2>&1
    fi
  fi
  echo "$(date '+%F %T') $name done"
done
