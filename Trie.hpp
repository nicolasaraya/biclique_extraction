#ifndef TRIE_HPP
#define TRIE_HPP

#include <Utils/Utils.hpp>
#include <Graph/Node.hpp>
#include <Graph/GraphStd.hpp>
#include <Shingle.hpp>
#include <Graph/BicliqueExtracted.hpp>


struct TrieNode 
{
  uInt treeIndex; 
  TrieNode* parent;
  uInt vertex;
  uInt weight = -1;
  std::vector<NodePtr> indices;
  std::vector<TrieNode*> childrens;
  // Unweighted: vertex -> child, built once a node has many children. A child is only created
  // when no child with that vertex exists, so the index finds the same child as the scan.
  std::unordered_map<uInt, TrieNode*>* childIndex = nullptr;
  uint32_t depth;
};

class Trie 
{
  public:
    Trie();
    ~Trie();
    void create(Signatures* nodes);
    void create(std::vector<NodePtr>*);
    std::vector<BicliquePtr>& getBicliques();
    void printForest();
    uint64_t size_bicliques = 0;
  private:
    TrieNode* find(uInt&, TrieNode*);
    TrieNode* find(Pair&, TrieNode*);
    void clear(TrieNode*);
    //void computeCandidatesBicliques(TrieNode*, std::vector<BicliquePtr>& );
    TrieNode* find_in_Forest(uInt);
    void insertInTree(TrieNode*, NodePtr);
    void insertNewTree(NodePtr);
    // --threads > 1 and a big cluster: group the nodes by root (first adjacent), create the
    // roots in order of first appearance (same forest order and treeIndex as the serial loop)
    // and insert each group in its own tree in parallel. Trees never share TrieNodes and each
    // tree only writes its own candidates[treeIndex], so the result is the serial one.
    bool createGrouped(const std::vector<NodePtr>& order);
    void printTrie();
    void printTree(TrieNode *);

    
    std::vector<TrieNode*> forest;
    std::vector<TrieNode*> candidates; 
    std::unordered_map<uInt, uInt> history; 
    // Root of each vertex. insertNewTree only creates a tree when find_in_Forest finds none,
    // so there is at most one root per vertex and the index returns the same root.
    std::unordered_map<uInt, TrieNode*> forestIndex;
    std::vector<BicliquePtr> potential_bicliques;
};

#endif