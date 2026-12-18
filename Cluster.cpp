#include <atomic>
#include <Graph/GraphStd.hpp>

#include <Cluster.hpp>
#include <Trie.hpp>
#include <Graph/BicliqueExtracted.hpp>

#include <iostream>
#include <memory>
#include <vector>
#include <unordered_map>
#include <AttrMgr.hpp>
#include <Utils/TaskMgr.hpp>



class Trie;

// PUBLIC METHODS 
// Cluster::Cluster(std::vector<NodePtr>& entry) : nodes(entry)
// {
//   t = std::make_unique<Trie>();
//   weighted = nodes.front()->isWeighted();
// }


Cluster::Cluster(std::vector<NodePtr>* entry) 
{
  nodes = entry;
  t = std::make_unique<Trie>();
  weighted = nodes->front()->isWeighted();
}

Cluster::Cluster(Signatures* entry) 
{
  signatures = entry;
  t = std::make_unique<Trie>();
  weighted = signatures->front()->ptrNode->isWeighted();
}

void Cluster::printMap()
{
  std::cout << "********MAP**********" << std::endl;
  if (weighted) {
    for (auto i : mapFrecuencyWeighted) {
      if (i.second > 2) {
        std::cout << "(" << i.first << ")" << ", freq: " << i.second << std::endl;
      }
    }
  } else {
    for (auto i : mapFrecuency) {
      std::cout << i.first << ", freq: " << i.second << std::endl;
    }
  }
}

void Cluster::updateFrecuency(uInt& id) 
{
  auto aux = mapFrecuency.find(id);
  if (aux != mapFrecuency.end()) { // existe
    mapFrecuency[id]++;
  } else {
    mapFrecuency[id] = 1; // insert freq 1;
  }
}

void Cluster::updateFrecuency(std::string& id)
{
  auto aux = mapFrecuencyWeighted.find((id));
  if (aux != mapFrecuencyWeighted.end()) { // existe
    mapFrecuencyWeighted[id]++;
  } else {
    mapFrecuencyWeighted[id] = 1; // insert freq 1;
  }
}
void Cluster::computeFrecuency()
{
  if (weighted) {
    for (auto& node : *nodes) {
      for (auto j = node->wAdjacentsBegin(); j != node->wAdjacentsEnd(); ++j) {   
        std::string node_id = std::to_string((*j).first) + "," + std::to_string((*j).second); 
        updateFrecuency(node_id);
      }
    }
  } else {
    // Same counts as updateFrecuency, with a single hash lookup per edge.
    size_t edges = 0;
    for (auto& node : *nodes) edges += node->edgesSize();
    mapFrecuency.reserve(edges);
    for (auto& node : *nodes) {
      for (auto j = node->adjacentsBegin(); j != node->adjacentsEnd(); ++j) {
        ++mapFrecuency[*j];
      }
    }
  }
}

void Cluster::computeFrecuencyFromSignatures()
{
  if(weighted){
    for (auto& signNode : *signatures) {
      auto& node = signNode->ptrNode;
      for (auto j = node->wAdjacentsBegin(); j != node->wAdjacentsEnd(); j++) {   
        std::string node_id = std::to_string((*j).first) + "," + std::to_string((*j).second); 
        updateFrecuency(node_id);
      }
    }
  } else {
    size_t edges = 0;
    for (auto& signNode : *signatures) edges += signNode->ptrNode->edgesSize();
    mapFrecuency.reserve(edges);
    for (auto& signNode : *signatures) {
      auto& node = signNode->ptrNode;
      for (auto j = node->adjacentsBegin(); j != node->adjacentsEnd(); j++) {
        ++mapFrecuency[*j];
      }
    }
  }
}

namespace {
  // Clusters with at least this many nodes are processed with --threads tasks inside.
  constexpr size_t kInnerParMinNodes = 1000;

  // Sorts every node of the cluster by frequency and moves its rare adjacents to the cache.
  // Each node only touches itself and reads the frequency map, so the nodes are independent.
  // Big cluster with --threads > 1: count frequencies in parallel into a dense array indexed by
  // vertex id (relaxed atomic increments; counts are the same as the map), then sort every node
  // with it. Returns false (nothing done) when the cluster is small or the ids are too sparse.
  template <typename GetNode>
  bool denseFrequencyAndSort(size_t n, GetNode getNode, uint16_t minFreq)
  {
    const int threads = AttrMgr::get().threads();
    if (threads <= 1 or n < kInnerParMinNodes) {
      return false;
    }
    uInt maxId = 0;
    size_t edges = 0;
    for (size_t i = 0; i < n; ++i) {
      NodePtr& node = getNode(i);
      edges += node->edgesSize();
      for (auto j = node->adjacentsBegin(); j != node->adjacentsEnd(); ++j) {
        maxId = std::max(maxId, *j);
      }
    }
    if (static_cast<uint64_t>(maxId) + 1 > 16 * static_cast<uint64_t>(edges) + 1024) {
      return false;  // too sparse: the dense array would cost more than the map
    }
    std::unique_ptr<std::atomic<uint32_t>[]> dense(new std::atomic<uint32_t>[static_cast<size_t>(maxId) + 1]());
    std::atomic<uint32_t>* f = dense.get();
    const size_t parts = static_cast<size_t>(threads) * 8;
    const size_t chunk = (n + parts - 1) / parts;
    {
      bq::TaskMgr mgr(threads);
      for (size_t b = 0; b < n; b += chunk) {
        const size_t e = std::min(n, b + chunk);
        mgr.submit([&getNode, f, b, e] {
          for (size_t i = b; i < e; ++i) {
            NodePtr& node = getNode(i);
            for (auto j = node->adjacentsBegin(); j != node->adjacentsEnd(); ++j) {
              f[*j].fetch_add(1, std::memory_order_relaxed);
            }
          }
        });
      }
      mgr.run();
    }
    {
      bq::TaskMgr mgr(threads);
      for (size_t b = 0; b < n; b += chunk) {
        const size_t e = std::min(n, b + chunk);
        mgr.submit([&getNode, f, b, e, minFreq] {
          for (size_t i = b; i < e; ++i) {
            getNode(i)->sortByFrecuencyAndCache(static_cast<const std::atomic<uint32_t>*>(f), minFreq);
          }
        });
      }
      mgr.run();
    }
    return true;
  }

  template <typename GetNode>
  void sortNodes(size_t n, GetNode getNode, std::unordered_map<uInt, uint32_t>* map, uint16_t minFreq)
  {
    auto body = [&](size_t b, size_t e) {
      for (size_t i = b; i < e; ++i) {
        getNode(i)->sortByFrecuencyAndCache(map, minFreq);
      }
    };
    const int threads = AttrMgr::get().threads();
    if (threads > 1 and n >= kInnerParMinNodes) {
      bq::TaskMgr mgr(threads);
      // More ranges than threads: node degrees are uneven.
      const size_t parts = static_cast<size_t>(threads) * 8;
      const size_t chunk = (n + parts - 1) / parts;
      for (size_t b = 0; b < n; b += chunk) {
        const size_t e = std::min(n, b + chunk);
        mgr.submit([&body, b, e] { body(b, e); });
      }
      mgr.run();
    } else {
      body(0, n);
    }
  }
}

void Cluster::computeHistogramFromSignatures()
{
  if (not weighted and denseFrequencyAndSort(signatures->size(), [this](size_t i) -> NodePtr& { return (*signatures)[i]->ptrNode; }, minFreq)) {
    std::sort(signatures->begin(), signatures->end(), std::bind(&Cluster::sortSizeCompSign, this, std::placeholders::_1, std::placeholders::_2));
    return;
  }
  computeFrecuencyFromSignatures();

  if (weighted) {
    for (auto& signNode : *signatures) {
      auto& node = signNode->ptrNode;
      node->sortByFrecuency(&mapFrecuencyWeighted);
      node->moveToCache(&mapFrecuencyWeighted, minFreq);
    }
  } else {
    sortNodes(signatures->size(), [this](size_t i) -> NodePtr& { return (*signatures)[i]->ptrNode; }, &mapFrecuency, minFreq);
  }

  std::sort(signatures->begin(), signatures->end(), std::bind(&Cluster::sortSizeCompSign, this, std::placeholders::_1, std::placeholders::_2));
}


void Cluster::computeHistogram()
{
  if (not weighted and denseFrequencyAndSort(nodes->size(), [this](size_t i) -> NodePtr& { return (*nodes)[i]; }, minFreq)) {
    std::sort(nodes->begin(), nodes->end(), std::bind(&Cluster::sortSizeComp, this, std::placeholders::_1, std::placeholders::_2));
    return;
  }
  computeFrecuency();

  if (weighted) {
    for (auto& node : *nodes) {
      node->sortByFrecuency(&mapFrecuencyWeighted);
      node->moveToCache(&mapFrecuencyWeighted, minFreq);
    }
  } else {
    sortNodes(nodes->size(), [this](size_t i) -> NodePtr& { return (*nodes)[i]; }, &mapFrecuency, minFreq);
  }

  std::sort(nodes->begin(), nodes->end(), std::bind(&Cluster::sortSizeComp, this, std::placeholders::_1, std::placeholders::_2));
}

void Cluster::computeTrie()
{
  if (nodes) {
    computeHistogram();
    t->create(nodes);
  } else {
    computeHistogramFromSignatures();
    t->create(signatures);
  }
  
}

std::vector<BicliquePtr>& Cluster::getBicliques()
{
  return t->getBicliques(); 
}

void Cluster::printCluster()
{
  
  std::cout << std::endl << "***************" << std::endl;
  if (nodes) {
    for (size_t i = 0; i < nodes->size(); ++i) {
      nodes->at(i)->print();
    }
  } else {
    for (size_t i = 0; i < signatures->size(); ++i) {
      signatures->at(i)->ptrNode->print();
    }
  }
  std::cout << "***************" << std::endl << std::endl;
}
 
bool Cluster::sortSizeCompSign(const SignNode& a, const SignNode& b)
{
  if (a->ptrNode->edgesSize() > b->ptrNode->edgesSize()) {
    return true;
  } else if (a->ptrNode->edgesSize() == b->ptrNode->edgesSize()) {
    return (a->ptrNode->getId() < b->ptrNode->getId());
  } else {
    return false;
  }
}

bool Cluster::sortSizeComp(const NodePtr& a, const NodePtr& b)
{
  if (a->edgesSize() > b->edgesSize()) {
    return true;
  } else if (a->edgesSize() == b->edgesSize()) {
    return (a->getId() < b->getId());
  } else {
    return false;
  }
}


