#!/bin/sh
# mx_queue.sh <variant>...   the shaft routes with every sweep (warp_code.py tier_mx), one variant after another, each
# in the trial loop's shared-prefix mode (LOCK_TRIAL_TREE) with a stop at the first missed drop (warp_codes.md).
# A variant is <route>:<start><gap>:<kill>[:<top>[:<lasts>]], e.g. S6:a1gs:m:RL; its batch is mx_<variant with _ for :>.
# Or GEN:<tag>:<rows>:<sweeps>:<start><gap>:<kill>:<lasts>[:p2] (warp_code.py gen_codes, the general form), e.g.
# GEN:T6oRL:17,15,25,23,21,19:LR/OUT/RL/*/*/*:a1gs:m:36,37,38,39; its batch is mx_<tag>_<start><gap>_<kill>[_p2],
# so give each choice of rows and fixed sweeps a tag of its own.
# For each variant:
#   1. the trial file scratch_spring/t_<batch>.txt (written once);
#   2. the codes without a result yet (all of them the first time) run as one tree batch into runs/<batch>, then what
#      is still missing the ordinary way, twice at most: so a queue that was cut off is simply started again;
#   3. a summary appended to scratch_spring/mx_summary.txt (warp_code.py passes);
#   4. every code that passes four drops or more run through all 60 drops, runs/<batch>_deep; a code that passes
#      eight there raises a notification on this Mac.
# It stops before the next variant if scratch_spring/mx_stop exists. JOBS (default 3), SLICE (default 256).
# Detached:  nohup sh levels/RRB-LMG-Q4G/mx_queue.sh S6:a1gs:m:RL ... >> extracted/levels/RRB-LMG-Q4G/scratch_spring/mx_queue.out 2>&1 &
cd "$(dirname "$0")/../.."
S=extracted/levels/RRB-LMG-Q4G/scratch_spring; R=extracted/levels/RRB-LMG-Q4G/runs; W=levels/RRB-LMG-Q4G/warp_code.py
for v in "$@"; do
  if [ -e $S/mx_stop ]; then echo "$(date '+%F %T') $S/mx_stop is there: not starting $v"; break; fi
  case "$v" in
    GEN:*) name=mx_$(echo "$v" | awk -F: '{ print $2 "_" $5 "_" $6 ($8 == "p2" ? "_p2" : "") }'); spec=tier$v ;;
    *) name=mx_$(echo "$v" | tr ':,' '__'); spec=tierMX:$v ;;
  esac
  [ -s $S/t_$name.txt ] || python3 -I $W trials $S/t_$name.txt "$spec" || continue
  pass=0; start=$(date +%s)
  while [ $pass -lt 3 ]; do
    python3 -I $W missing $S/t_$name.txt $R/$name/trials.jsonl $S/t_${name}_todo.txt > /dev/null
    [ -s $S/t_${name}_todo.txt ] || break
    pass=$((pass + 1)); tree=LOCK_TRIAL_TREE=${SLICE:-256}; [ $pass -gt 1 ] && tree=LOCK_TRIAL_TREE_OFF=1
    echo "$(date '+%F %T') $name pass $pass: $(wc -l < $S/t_${name}_todo.txt | tr -d ' ') codes"
    env $tree LOCK_TRIAL_STOP_MISS=1 BUILD=build/smm2_rrb4 sh levels/RRB-LMG-Q4G/trials.sh $name $S/t_${name}_todo.txt ${JOBS:-3} 12870 > $S/$name.p$pass.out 2>&1
  done
  { echo "$(date '+%F %T') $v: $(( $(date +%s) - start )) s, $pass passes"
    python3 -I $W passes $R/$name/trials.jsonl --deep 4 --trials $S/t_$name.txt --out $S/t_${name}_deep.txt; } >> $S/mx_summary.txt 2>&1
  if [ -s $S/t_${name}_deep.txt ] && [ ! -s $R/${name}_deep/trials.jsonl ]; then
    SNAP=162:12300:50:356 BUILD=build/smm2_rrb4 sh levels/RRB-LMG-Q4G/trials.sh ${name}_deep $S/t_${name}_deep.txt ${JOBS:-3} 28100 > $S/${name}_deep.out 2>&1
    python3 -I $W passes $R/${name}_deep/trials.jsonl --alarm 8 >> $S/mx_summary.txt 2>&1
    if [ $? -eq 3 ]; then
      echo "*** $name: a code passes eight drops or more (see above) ***" >> $S/mx_summary.txt
      osascript -e "display notification \"A code of $name passes eight drops or more: scratch_spring/mx_summary.txt\" with title \"RRB-LMG-Q4G\" sound name \"Glass\"" > /dev/null 2>&1
    fi
  fi
  echo "$(date '+%F %T') $name done"
done
