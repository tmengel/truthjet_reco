// Rebuild the truth jets of an MDC2 DST with TruthJetFixer and write them to a small DST (EventHeader + truth jets).
// Also the test of the module: with test = true the jets are written next to the originals as
//   AntiKt_Truth_r0X_fixed  (TruthJetFixer)
//   AntiKt_Truth_r0X_std    (TruthJetFixer with set_add_missing(false) = the standard truth jet input)
// and compare_truth_jets.C checks _std against the DST jets and _fixed against a reference.
//   source $OPT_SPHENIX/bin/setup_local.sh <truthjetfixer install>
//   root -l -b -q 'Fun4All_TruthJetFixer.C("DST_..._pass2-00100.root", "truthjets.root", 0, true)'
#include <fun4all/Fun4AllDstInputManager.h>
#include <fun4all/Fun4AllDstOutputManager.h>
#include <fun4all/Fun4AllServer.h>

#include <truthjetfixer/TruthJetFixer.h>

R__LOAD_LIBRARY(libfun4all.so)
R__LOAD_LIBRARY(libg4dst.so)   // dictionaries of everything on a simulation DST
R__LOAD_LIBRARY(libtruthjetfixer.so)

void Fun4All_TruthJetFixer(const char *dst, const char *outfile = "truthjets.root", const int nevents = 0, const bool test = false)
{
  Fun4AllServer *se = Fun4AllServer::instance();
  se->Verbosity(0);

  auto *in = new Fun4AllDstInputManager("DSTIN");
  in->AddFile(dst);
  se->registerInputManager(in);

  const std::vector<float> radii = {0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8};
  auto *fix = new TruthJetFixer();
  if (test)
  {
    fix->set_output_suffix("_fixed");
  }
  se->registerSubsystem(fix);
  if (test)
  {
    auto *std_jets = new TruthJetFixer("TruthJetFixer_std");
    std_jets->set_output_suffix("_std");
    std_jets->set_add_missing(false);
    se->registerSubsystem(std_jets);
  }

  auto *out = new Fun4AllDstOutputManager("DSTOUT", outfile);
  out->AddNode("EventHeader");
  for (const float r : radii)
  {
    const std::string n = Form("AntiKt_Truth_r%02d", static_cast<int>(std::lround(r * 10)));
    out->AddNode(n);
    if (test)
    {
      out->AddNode(n + "_fixed");
      out->AddNode(n + "_std");
    }
  }
  se->registerOutputManager(out);

  se->run(nevents);
  se->End();
  delete se;
}
