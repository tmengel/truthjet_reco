# TruthJetFixer

A Fun4All module that rebuilds the anti-kT truth jets of sPHENIX simulation DSTs with the particles
that one MDC2 production left out of them.

## The problem

In the MDC2 run-31 Au+Au-embedded PYTHIA **jet20 and jet30** samples produced on 2025-08-24, the eta (221)
and K0 (311) mesons that PYTHIA leaves stable, and everything they decay into in GEANT, are missing from
the sPHENIX-primary particle list. `TruthJetInput` builds the truth jets from that list, so the
`AntiKt_Truth_r0X` jets of those DSTs lack about 8 % of the PYTHIA pT: 28 % of R = 0.4 truth jets above
10 GeV lose more than 10 % of their pT, and a jet carried by one such meson has no truth jet at all.
Re-running the standard truth jet reconstruction on these DSTs gives the same jets, because the particles
are missing from its input.

The cause was fixed in coresoftware (`PHG4TruthTrackingAction`, commit `dc058d601`, 2026-01-24). Samples
simulated after that (for example run-31 jet10 of 2026-03-10) are not affected, and for them this module
returns the standard jets unchanged.

## What the module does

Jet input = the standard input (sPHENIX primaries of the signal embedding stream) **plus** every status-1
generator particle of the same stream that has no sPHENIX-primary descendant. Those are exactly the dropped
particles. The particle selection (no neutrinos, muons or taus; |eta| < 4) and the clustering
(`FastJetAlgo`, anti-kT, no jet pT threshold) are those of the standard truth jets.

It needs two nodes on the node tree: `G4TruthInfo` and `PHHepMCGenEventMap`.

## Build

In the sPHENIX environment the macro will run in:

```
source /opt/sphenix/core/bin/sphenix_setup.sh -n new
./build.sh                      # builds in ./build, installs into ./install (or: ./build.sh /some/install/dir)
```

## Use

Before running the macro:

```
source $OPT_SPHENIX/bin/setup_local.sh /sphenix/user/tmengel/truthjet_reco/install
```

In the macro, after the input managers and before anything that reads truth jets:

```cpp
#include <truthjetfixer/TruthJetFixer.h>
R__LOAD_LIBRARY(libtruthjetfixer.so)
...
se->registerSubsystem(new TruthJetFixer());
```

That is all: by default the module refills the truth jet nodes `AntiKt_Truth_r02` ... `AntiKt_Truth_r08` in
place, so every later module sees the corrected jets under the usual names. (The DST file on disk is not
changed; write the nodes out if you want to keep them.)

Options:

| Call | Effect | Default |
|---|---|---|
| `set_output_suffix("_fixed")` | write new nodes `AntiKt_Truth_r0X_fixed` and leave the originals alone | `""` (refill in place) |
| `set_radii({0.3, 0.4})` | jet radii | 0.2 to 0.8 in steps of 0.1 |
| `set_node_prefix("AntiKt_Truth")` | node name prefix | `AntiKt_Truth` |
| `add_embedding_id(2)` | embedding streams to use | every stream with id > 0 (embedded PYTHIA is 2, PYTHIA alone 1) |
| `set_add_missing(false)` | sPHENIX primaries only, i.e. the standard truth jets (for checks) | `true` |
| `set_eta_range(-4, 4)` | particle eta range | -4 to 4 |

The `End` printout gives the number of generator particles added and their particle ids. In a correct
production it is 0.

Jet constituents: sPHENIX primaries are stored as (`Jet::PARTICLE`, G4 track id) as usual; the added
generator particles as (`Jet::HEPMC_IMPORT`, HepMC barcode).

## Example and test

`macros/Fun4All_TruthJetFixer.C` runs the module over one DST and writes the truth jets to a small file.
To validate on a DST of your own: `validation/run_validation.sh <DST> [reference skim] [events]`
(results in `validation/out/`; the numbers below are in `validation/results_20261123.txt`).
With its last argument `true` it writes `_fixed` and `_std` nodes next to the originals, and
`validation/compare_truth_jets.C` compares them.

Result of that test (release new.15, 2026-11-23, R = 0.3 jets above 1 GeV):

| Sample, segment 100 | Standard input rebuilt = DST jets | Fixed = reference | Events changed by the fix | Particles added |
|---|---|---|---|---|
| jet30 (affected) | 200 / 200 events | 188 / 188 events | 142 / 200 | 470 (K0 380, eta 90) |
| jet20 (affected) | 200 / 200 events | 191 / 191 events | 145 / 200 | 490 (K0 398, eta 92) |
| jet10 (not affected) | 200 / 200 events | n/a | 0 / 200 | 0 |

The reference is the truth-jet rebuild used in the PPG14 Au+Au dijet analysis (a stand-alone ROOT macro
with the same particle selection). The in-place mode gives the same jets as the `_fixed` nodes (60 / 60
events, R = 0.4).

## Notes

- Run and validated with new.15. It also compiles and links in ana.582 and in the current `new`, where it has not been run.
- The run time is that of reading `G4TruthInfo` (about 1.5 s per event for these embedded DSTs); the module
  itself is negligible.
- For a sample that is not embedded and whose particles carry embedding id 0, call `add_embedding_id(0)`.
- Clustering only the generator particles is not a substitute: on the unaffected jet10 sample it
  reproduces the standard truth jets in only 42 % of the cases, because GEANT decays particles that the
  generator leaves stable.

## Layout

```
README.md                         this file
build.sh                          build and install
src/                              the module (TruthJetFixer.h, TruthJetFixer.cc, autotools files)
macros/Fun4All_TruthJetFixer.C    example: run over a DST, write the truth jets
validation/                       run_validation.sh, compare_truth_jets.C, results_20261123.txt
```
