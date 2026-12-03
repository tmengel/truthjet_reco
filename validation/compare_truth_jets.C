// Check of TruthJetFixer on the output of Fun4All_TruthJetFixer.C(..., test = true), R = 0.3:
//  1. _std (standard input rebuilt) against the jets of the DST: must be identical
//  2. _fixed against a reference skim with rebuilt truth jets (truth_jet_pT, R = 0.3, matched by evtsequence), if given
//  3. _fixed against the DST jets: how many events and jets change
// Jets above ptmin (GeV) are compared as pT-sorted lists.
//   root -l -b -q 'compare_truth_jets.C("truthjets.root", "skim.root", 1.0)'
R__LOAD_LIBRARY(libjetbase_io.so)
R__LOAD_LIBRARY(libffaobjects.so)
#include <ffaobjects/EventHeader.h>
#include <jetbase/Jet.h>
#include <jetbase/JetContainer.h>

void compare_truth_jets(const char *file, const char *ref = "", const float ptmin = 1.0)
{
  TFile f(file);
  TTree *t = (TTree *) f.Get("T");
  EventHeader *eh = nullptr;
  JetContainer *jd = nullptr, *jf = nullptr, *js = nullptr;
  t->SetBranchAddress("DST#EventHeader", &eh);
  t->SetBranchAddress("DST#ANTIKT#TRUTH#AntiKt_Truth_r03", &jd);
  t->SetBranchAddress("DST#ANTIKT#TRUTH#AntiKt_Truth_r03_fixed", &jf);
  t->SetBranchAddress("DST#ANTIKT#TRUTH#AntiKt_Truth_r03_std", &js);
  auto pts = [&](JetContainer *c)
  {
    std::vector<float> v;
    for (auto *j : *c)
    {
      if (j->get_pt() >= ptmin) v.push_back(j->get_pt());
    }
    std::sort(v.rbegin(), v.rend());
    return v;
  };
  auto same = [](const std::vector<float> &a, const std::vector<float> &b, double &dmax)
  {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) dmax = std::max(dmax, (double) std::fabs(a[i] - b[i]) / std::max(a[i], 1.f));
    return dmax < 1e-4;
  };
  // reference: evtsequence -> sorted truth jet pT
  std::map<int, std::vector<float>> refpt;
  if (std::string(ref) != "")
  {
    TFile fr(ref);
    TTree *tr = (TTree *) fr.Get("T");
    int seq = 0;
    std::vector<float> *tp = nullptr;
    tr->SetBranchAddress("evtsequence", &seq);
    tr->SetBranchAddress("truth_jet_pT", &tp);
    for (long i = 0; i < tr->GetEntries(); ++i)
    {
      tr->GetEntry(i);
      std::vector<float> v;
      for (float x : *tp)
        if (x >= ptmin) v.push_back(x);
      std::sort(v.rbegin(), v.rend());
      refpt[seq] = v;
    }
  }
  long n = 0, n_std_ok = 0, n_ref = 0, n_ref_ok = 0, n_changed = 0, jets_dst = 0, jets_fix = 0;
  double d_std = 0, d_ref = 0;
  for (long i = 0; i < t->GetEntries(); ++i)
  {
    t->GetEntry(i);
    ++n;
    const auto vd = pts(jd), vf = pts(jf), vs = pts(js);
    double d = 0;
    if (same(vs, vd, d)) ++n_std_ok;
    d_std = std::max(d_std, d);
    double d2 = 0;
    if (!same(vf, vd, d2)) ++n_changed;
    jets_dst += vd.size();
    jets_fix += vf.size();
    auto it = refpt.find(eh->get_EvtSequence());
    if (it != refpt.end())
    {
      ++n_ref;
      double d3 = 0;
      if (same(vf, it->second, d3)) ++n_ref_ok;
      d_ref = std::max(d_ref, d3);
    }
  }
  printf("CHECK %s, R = 0.3 jets above %.1f GeV, %ld events\n", file, ptmin, n);
  printf("CHECK 1. standard input rebuilt == DST jets: %ld / %ld events identical (max relative pT difference %.2g)\n", n_std_ok, n, d_std);
  if (n_ref) printf("CHECK 2. fixed == reference: %ld / %ld matched events identical (max relative pT difference %.2g)\n", n_ref_ok, n_ref, d_ref);
  printf("CHECK 3. fixed differs from the DST jets in %ld / %ld events; jets %ld (DST) -> %ld (fixed)\n", n_changed, n, jets_dst, jets_fix);
}
