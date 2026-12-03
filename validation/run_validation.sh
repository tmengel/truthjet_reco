#!/bin/bash
# Validation of TruthJetFixer on one DST (about 5 min for 200 embedded events). Run after ./build.sh, in the same environment.
#   validation/run_validation.sh <DST with G4TruthInfo, PHHepMCGenEventMap and AntiKt_Truth_r0X> [reference skim] [events]
# Writes validation/out/<DST name>.{root,log,txt}. Checks (R = 0.3 jets above 1 GeV):
#   1. the standard truth jet input rebuilt by the module reproduces the jets stored on the DST (must be all events)
#   2. the fixed jets equal a reference (tree T with evtsequence and truth_jet_pT), if one is given
#   3. how many events the fix changes (0 for an unaffected sample)
TOP=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
DST=$1; REF=${2:-}; NEV=${3:-0}
[ -s "$DST" ] || { echo "usage: $0 <DST> [reference skim] [events]"; exit 1; }
[ -n "$OFFLINE_MAIN" ] || { echo "set up the sPHENIX environment first"; exit 1; }
source $OPT_SPHENIX/bin/setup_local.sh $TOP/install > /dev/null
O=$TOP/validation/out; mkdir -p $O; N=$(basename $DST .root)
root -l -b -q "$TOP/macros/Fun4All_TruthJetFixer.C(\"$DST\", \"$O/$N.root\", $NEV, true)" > $O/$N.log 2>&1
grep "TruthJetFixer::End" $O/$N.log | tee $O/$N.txt
root -l -b -q "$TOP/validation/compare_truth_jets.C(\"$O/$N.root\", \"$REF\", 1.0)" 2>&1 | grep CHECK | tee -a $O/$N.txt
