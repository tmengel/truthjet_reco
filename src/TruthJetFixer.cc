#include "TruthJetFixer.h"

#include <jetbase/FastJetAlgo.h>
#include <jetbase/Jet.h>
#include <jetbase/JetContainer.h>
#include <jetbase/JetContainerv1.h>
#include <jetbase/Jetv2.h>

#include <g4main/PHG4Particle.h>
#include <g4main/PHG4TruthInfoContainer.h>

#include <phhepmc/PHHepMCGenEvent.h>
#include <phhepmc/PHHepMCGenEventMap.h>

#include <fun4all/Fun4AllReturnCodes.h>

#include <phool/PHCompositeNode.h>
#include <phool/PHIODataNode.h>
#include <phool/PHNodeIterator.h>
#include <phool/getClass.h>
#include <phool/phool.h>

#include <HepMC/GenEvent.h>
#include <HepMC/GenParticle.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <set>
#include <utility>

TruthJetFixer::TruthJetFixer(const std::string &name)
  : SubsysReco(name)
{
}

TruthJetFixer::~TruthJetFixer() = default;

std::string TruthJetFixer::radius_tag(const float r)
{
  // 0.3 -> "r03", 1.0 -> "r10" (the naming of the MDC2 truth jet nodes)
  char buf[16];
  std::snprintf(buf, sizeof(buf), "r%02d", static_cast<int>(std::lround(r * 10)));
  return buf;
}

bool TruthJetFixer::use_stream(const int id) const
{
  if (m_embed_ids.empty())
  {
    return id > 0;
  }
  return std::find(m_embed_ids.begin(), m_embed_ids.end(), id) != m_embed_ids.end();
}

int TruthJetFixer::InitRun(PHCompositeNode *topNode)
{
  PHNodeIterator iter(topNode);
  auto *dstNode = dynamic_cast<PHCompositeNode *>(iter.findFirst("PHCompositeNode", "DST"));
  if (!dstNode)
  {
    std::cout << PHWHERE << " no DST node, abort" << std::endl;
    return Fun4AllReturnCodes::ABORTRUN;
  }
  m_names.clear();
  m_containers.clear();
  m_algos.clear();
  for (const float r : m_radii)
  {
    const std::string name = m_prefix + "_" + radius_tag(r) + m_suffix;
    auto *jets = findNode::getClass<JetContainer>(topNode, name);
    if (!jets)
    {
      // as JetReco: DST/ANTIKT/TRUTH/<name>
      PHNodeIterator dstIter(dstNode);
      auto *algoNode = dynamic_cast<PHCompositeNode *>(dstIter.findFirst("PHCompositeNode", "ANTIKT"));
      if (!algoNode)
      {
        algoNode = new PHCompositeNode("ANTIKT");
        dstNode->addNode(algoNode);
      }
      PHNodeIterator algoIter(algoNode);
      auto *inputNode = dynamic_cast<PHCompositeNode *>(algoIter.findFirst("PHCompositeNode", "TRUTH"));
      if (!inputNode)
      {
        inputNode = new PHCompositeNode("TRUTH");
        algoNode->addNode(inputNode);
      }
      jets = new JetContainerv1();
      inputNode->addNode(new PHIODataNode<PHObject>(jets, name, "PHObject"));
      if (m_suffix.empty())
      {
        std::cout << "TruthJetFixer::InitRun - " << name << " was not on the DST, created it" << std::endl;
      }
    }
    m_names.push_back(name);
    m_containers.push_back(jets);
    m_algos.push_back(std::make_unique<FastJetAlgo>(Jet::ANTIKT, r));
  }
  std::cout << "TruthJetFixer::InitRun - " << (m_suffix.empty() ? "refilling in place:" : "writing:");
  for (const auto &n : m_names)
  {
    std::cout << " " << n;
  }
  std::cout << "; embedding streams: ";
  if (m_embed_ids.empty())
  {
    std::cout << "every id > 0";
  }
  else
  {
    for (const int id : m_embed_ids)
    {
      std::cout << id << " ";
    }
  }
  std::cout << "; " << (m_add_missing ? "sPHENIX primaries + generator particles without an sPHENIX-primary descendant"
                                      : "sPHENIX primaries only (standard truth jets)")
            << std::endl;
  return Fun4AllReturnCodes::EVENT_OK;
}

int TruthJetFixer::process_event(PHCompositeNode *topNode)
{
  ++m_nevents;
  auto *truth = findNode::getClass<PHG4TruthInfoContainer>(topNode, "G4TruthInfo");
  if (!truth)
  {
    std::cout << PHWHERE << " no G4TruthInfo node, abort" << std::endl;
    return Fun4AllReturnCodes::ABORTRUN;
  }
  auto *genmap = findNode::getClass<PHHepMCGenEventMap>(topNode, "PHHepMCGenEventMap");
  if (m_add_missing && !genmap && m_nevents == 1)
  {
    std::cout << PHWHERE << " no PHHepMCGenEventMap node: nothing can be added, the jets are the standard ones" << std::endl;
  }

  std::vector<Jet *> inputs;  // owned here
  auto add = [&](const int pid, const double px, const double py, const double pz, const double e, const Jet::SRC src, const unsigned int id)
  {
    // TruthJetInput(Jet::PARTICLE) selection
    if (std::abs(pid) >= 12 && std::abs(pid) <= 16)
    {
      return false;
    }
    if (px == 0 && py == 0)
    {
      return false;
    }
    const double eta = std::asinh(pz / std::sqrt(px * px + py * py));
    if (eta < m_eta_min || eta > m_eta_max)
    {
      return false;
    }
    Jet *p = new Jetv2();
    p->set_px(px);
    p->set_py(py);
    p->set_pz(pz);
    p->set_e(e);
    p->insert_comp(src, id);
    p->set_id(inputs.size());
    inputs.push_back(p);
    return true;
  };

  // sPHENIX primaries of the selected streams (the standard truth jet input); remember the generator particle
  // each one comes from
  std::map<int, std::set<int>> barcodes;
  int n_other_streams = 0;
  auto range = truth->GetSPHENIXPrimaryParticleRange();
  for (auto it = range.first; it != range.second; ++it)
  {
    PHG4Particle *p = it->second;
    const int stream = truth->isEmbeded(p->get_track_id());
    if (!use_stream(stream))
    {
      ++n_other_streams;
      continue;
    }
    add(p->get_pid(), p->get_px(), p->get_py(), p->get_pz(), p->get_e(), Jet::PARTICLE, p->get_track_id());
    if (PHG4Particle *primary = truth->GetParticle(p->get_primary_id()))
    {
      barcodes[stream].insert(primary->get_barcode());
    }
  }
  m_nprimaries += inputs.size();
  if (m_nevents == 1 && inputs.empty() && n_other_streams > 0)
  {
    std::cout << PHWHERE << " first event: no sPHENIX primary in the selected embedding streams (" << n_other_streams
              << " in others); for a sample that is not embedded use add_embedding_id(0)" << std::endl;
  }

  // status-1 generator particles of the same streams with no sPHENIX-primary descendant: what the 2025-08
  // jet20 / jet30 productions dropped (eta, K0); nothing in a correct production
  if (m_add_missing && genmap)
  {
    long added = 0;
    for (auto &entry : *genmap)
    {
      PHHepMCGenEvent *genevent = entry.second;
      if (!genevent || !use_stream(genevent->get_embedding_id()))
      {
        continue;
      }
      HepMC::GenEvent *event = genevent->getEvent();
      if (!event)
      {
        continue;
      }
      const auto &seen = barcodes[genevent->get_embedding_id()];
      for (auto pit = event->particles_begin(); pit != event->particles_end(); ++pit)
      {
        const HepMC::GenParticle *g = *pit;
        if (g->status() != 1 || seen.count(g->barcode()))
        {
          continue;
        }
        const auto &m = g->momentum();
        if (add(g->pdg_id(), m.px(), m.py(), m.pz(), m.e(), Jet::HEPMC_IMPORT, static_cast<unsigned int>(g->barcode())))
        {
          ++added;
          ++m_added_pid[g->pdg_id()];
        }
      }
    }
    m_nadded += added;
    if (added > 0)
    {
      ++m_nevents_added;
    }
  }

  // cluster into each container (as JetReco::FillJetContainer)
  for (size_t i = 0; i < m_names.size(); ++i)
  {
    auto *jets = findNode::getClass<JetContainer>(topNode, m_names[i]);
    if (!jets)
    {
      std::cout << PHWHERE << " lost node " << m_names[i] << ", abort" << std::endl;
      for (auto *p : inputs)
      {
        delete p;
      }
      return Fun4AllReturnCodes::ABORTRUN;
    }
    jets->Reset();
    m_algos[i]->cluster_and_fill(inputs, jets);
    jets->insert_src(Jet::PARTICLE);
    if (m_add_missing)
    {
      jets->insert_src(Jet::HEPMC_IMPORT);
    }
  }
  for (auto *p : inputs)
  {
    delete p;
  }
  return Fun4AllReturnCodes::EVENT_OK;
}

int TruthJetFixer::End(PHCompositeNode * /*topNode*/)
{
  std::cout << "TruthJetFixer::End - " << m_nevents << " events, " << (m_nevents > 0 ? static_cast<double>(m_nprimaries) / m_nevents : 0)
            << " sPHENIX primaries per event used; generator particles added: " << m_nadded << " in " << m_nevents_added << " events";
  if (!m_added_pid.empty())
  {
    std::vector<std::pair<long, int>> v;
    for (const auto &[pid, n] : m_added_pid)
    {
      v.emplace_back(n, pid);
    }
    std::sort(v.rbegin(), v.rend());
    std::cout << " (pid: count";
    for (size_t i = 0; i < v.size() && i < 6; ++i)
    {
      std::cout << ", " << v[i].second << ": " << v[i].first;
    }
    std::cout << ")";
  }
  std::cout << std::endl;
  return Fun4AllReturnCodes::EVENT_OK;
}
