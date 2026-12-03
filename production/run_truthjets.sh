#!/bin/bash
# Fixed truth-jet DSTs for a block of segments of an MDC2 run-31 Au+Au-embedded sample (2025-08 production).
#   run_truthjets.sh <sample: jet20|jet30> <first segment> <number of segments>
# Per segment: Fun4All_TruthJetFixer.C on the pass-2 DST -> DST_TRUTH_JET_FIXED_<sample>_hijing31-<segment>.root with EventHeader and
# AntiKt_Truth_r02 ... r08 (the corrected jets under the standard node names). A segment is kept only if the number of events
# written equals the number read; its line in the job manifest gives events and generator particles added.
SAMPLE=$1; FIRST=$2; NSEG=$3
TOP=/sphenix/user/tmengel/truthjet_reco
IN=/sphenix/tg/tg01/jets/tmengel/ppg14/sim_scaling/08_14_2026_v001/dsts/${SAMPLE}_hijing/scaled
OUT=/sphenix/tg/tg01/jets/tmengel/truthjet_reco/${SAMPLE}_hijing31; mkdir -p $OUT/manifests || exit 1
source /opt/sphenix/core/bin/sphenix_setup.sh -n new.15; source $OPT_SPHENIX/bin/setup_local.sh $TOP/install
cd "${_CONDOR_SCRATCH_DIR:-$(mktemp -d)}" || exit 1
M=manifest_$(printf "%05d" $FIRST).txt; : > $M
for (( s=FIRST; s<FIRST+NSEG; ++s )); do
  S5=$(printf "%05d" $s); DST=$IN/DST_SCALED_${SAMPLE}_hijing31_pass2-$S5.root; O=DST_TRUTH_JET_FIXED_${SAMPLE}_hijing31-$S5.root
  [ -s $DST ] || { echo "$S5 missing_input" >> $M; continue; }
  root -l -b -q "$TOP/macros/Fun4All_TruthJetFixer.C(\"$DST\", \"$O\", 0, false)" > log_$S5.txt 2>&1
  nin=$(grep "TruthJetFixer::End" log_$S5.txt | sed 's/.*End - \([0-9]*\) events.*/\1/'); add=$(grep "TruthJetFixer::End" log_$S5.txt | sed 's/.*particles added: \([0-9]*\) in \([0-9]*\) events.*/\1 \2/')
  nout=$(root -l -b -q -e "TFile f(\"$O\"); TTree*t=(TTree*)f.Get(\"T\"); printf(\"NOUT %lld\\n\", t ? t->GetEntries() : -1);" 2>/dev/null | awk '/NOUT/{print $2}')
  if [ -n "$nin" ] && [ "$nin" -gt 0 ] && [ "$nin" = "$nout" ]; then cp $O $OUT/$O.tmp && mv $OUT/$O.tmp $OUT/$O && echo "$S5 ok $nin $add" >> $M; else echo "$S5 failed in=$nin out=$nout" >> $M; tail -3 log_$S5.txt; fi
  rm -f $O
done
cp $M $OUT/manifests/$M; cat $M
