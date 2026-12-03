#ifndef TRUTHJETFIXER_TRUTHJETFIXER_H
#define TRUTHJETFIXER_TRUTHJETFIXER_H

#include <fun4all/SubsysReco.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

class FastJetAlgo;
class JetContainer;
class PHCompositeNode;

/// \class TruthJetFixer
///
/// \brief Rebuilds the anti-kT truth jets with the particles that the MDC2 run-31 Au+Au-embedded
/// jet20 and jet30 productions (2025-08) leave out.
///
/// In those DSTs PYTHIA's stable eta (221) and K0 (311), and everything they decay into in GEANT, are
/// missing from the sPHENIX-primary list that TruthJetInput reads, so about 8 % of the PYTHIA pT is
/// missing from the truth jets (fixed in coresoftware by commit dc058d601, 2026-01-24).
///
/// Jet input = what TruthJetInput(Jet::PARTICLE) uses (sPHENIX primaries of the selected embedding
/// streams) plus every status-1 generator particle (PHHepMCGenEventMap) of the same stream with no
/// sPHENIX-primary descendant, i.e. exactly the particles the production dropped. Same particle
/// selection as TruthJetInput (no neutrinos, muons or taus; |eta| < 4) and the same clustering
/// (FastJetAlgo, anti-kT). Where nothing was dropped (any other production) the jets are identical to
/// the standard ones.
///
/// Usage: register it after the input managers and before anything that reads truth jets:
///   se->registerSubsystem(new TruthJetFixer());
/// By default it refills the truth jet nodes in place (AntiKt_Truth_r02 ... r08 that exist on the
/// DST), so the rest of the macro needs no change. set_output_suffix("_fixed") writes new nodes
/// (AntiKt_Truth_r03_fixed, ...) next to the original ones instead.
/// Constituents: sPHENIX primaries as (Jet::PARTICLE, G4 track id), added generator particles as
/// (Jet::HEPMC_IMPORT, HepMC barcode).
class TruthJetFixer : public SubsysReco
{
 public:
  explicit TruthJetFixer(const std::string &name = "TruthJetFixer");
  ~TruthJetFixer() override;

  int InitRun(PHCompositeNode *topNode) override;
  int process_event(PHCompositeNode *topNode) override;
  int End(PHCompositeNode *topNode) override;

  /// jet radii (default 0.2, 0.3, ..., 0.8); node name <prefix>_r02, _r03, ...
  void set_radii(const std::vector<float> &r) { m_radii = r; }
  /// node name prefix (default AntiKt_Truth)
  void set_node_prefix(const std::string &p) { m_prefix = p; }
  /// "" (default): refill the existing nodes; anything else: new nodes <prefix>_r0X<suffix>
  void set_output_suffix(const std::string &s) { m_suffix = s; }
  /// embedding streams to use (G4 truth embedding id = PHHepMCGenEventMap key);
  /// default: every stream with id > 0, i.e. the signal (embedded PYTHIA is 2, PYTHIA alone 1)
  void add_embedding_id(const int id) { m_embed_ids.push_back(id); }
  /// false: sPHENIX primaries only, i.e. the standard truth jets (for checks)
  void set_add_missing(const bool b) { m_add_missing = b; }
  /// particle eta range (default -4 ... 4, as TruthJetInput)
  void set_eta_range(const float lo, const float hi)
  {
    m_eta_min = lo;
    m_eta_max = hi;
  }

 private:
  bool use_stream(const int id) const;
  static std::string radius_tag(const float r);

  std::vector<float> m_radii{0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8};
  std::string m_prefix{"AntiKt_Truth"};
  std::string m_suffix;
  std::vector<int> m_embed_ids;
  bool m_add_missing{true};
  float m_eta_min{-4};
  float m_eta_max{4};

  std::vector<std::string> m_names;
  std::vector<JetContainer *> m_containers;
  std::vector<std::unique_ptr<FastJetAlgo>> m_algos;

  long m_nevents{0};
  long m_nevents_added{0};
  long m_nadded{0};
  long m_nprimaries{0};
  std::map<int, long> m_added_pid;
};

#endif  // TRUTHJETFIXER_TRUTHJETFIXER_H
