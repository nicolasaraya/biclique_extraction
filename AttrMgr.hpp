#ifndef ATTRIBUTE_MANAGER
#define ATTRIBUTE_MANAGER

#include <cstdint>
#include <unordered_map>
#include <string>
#include <unordered_set>
#include <cstdlib>

class AttrMgr
{
  public:
    static AttrMgr& get() {
      static AttrMgr instance;
      return instance;
    }

    void parseArguments(int argc, char const *argv[]);
    // --profile balanced|communities|compression: fills the options the user did not pass.
    //   balanced (default): the adaptive parameters of main, nothing else changes.
    //   communities: large bicliques fast (maxIterations 1, minS 10, minC 10, extractDuplicates 1).
    //   compression: smallest output (adaptiveMode 1, maxIterations 20, stopGain 0.5,
    //                extractDuplicates 1).
    void applyProfile();
    void show();
    void showDescription();
    
    //accessors
    std::string file() const { return arguments.at(_file); }
    uint16_t numSignatures() const { return static_cast<uint16_t>(std::atoi(arguments.at(_numSignatures).c_str())); }
    uint32_t minClusterSize() const { return static_cast<uint32_t>(std::atoi(arguments.at(_minClusterSize).c_str())); }
    uint32_t bicliqueSize() const { return static_cast<uint32_t>(std::atoi(arguments.at(_bicliqueSize).c_str()));}
    uint32_t minAdyNodes() const { return static_cast<uint32_t>(std::atoi(arguments.at(_minAdyNodes).c_str()));}
    uint16_t bsDecrease() const { return static_cast<uint16_t>(std::atoi(arguments.at(_bsDecrease).c_str())); }
    uint32_t shingleSize() const { return static_cast<uint32_t>(std::atoi(arguments.at(_shingleSize).c_str()));}
    bool selfLoop() const { return std::stoi(arguments.at(_selfLoop)); }
    uint32_t threshold() const { return static_cast<uint32_t>(std::atoi(arguments.at(_threshold).c_str()));}
    bool weighted() const { return std::stoi(arguments.at(_weighted)); }
    uint16_t maxIterations() const { return static_cast<uint16_t>(std::atoi(arguments.at(_maxIterations).c_str())); }
    bool optimize() const { return std::stoi(arguments.at(_adaptive)); }
    bool adaptive() const { return std::stoi(arguments.at(_adaptive)); }
    uint16_t lowerBound() const { return static_cast<uint16_t>(std::atoi(arguments.at(_lowerBound).c_str())); }
    uint16_t upperBound() const { return static_cast<uint16_t>(std::atoi(arguments.at(_upperBound).c_str())); }
    bool useDelta() const { return std::stoi(arguments.at(_useDelta)); }
    bool saveTxt() const { return std::stoi(arguments.at(_saveTxt)); }
    bool saveBin() const { return std::stoi(arguments.at(_saveBin)); }
    // --seed N (N >= 0): seed the MinHash generator once per run, so the output is reproducible.
    // Default -1 keeps the original behavior (srand(time(NULL)) on every Shingle construction).
    bool hasSeed() const { return std::atoll(arguments.at(_seed).c_str()) >= 0; }
    unsigned seed() const { return static_cast<unsigned>(std::atoll(arguments.at(_seed).c_str())); }
    // --threads N: N > 1 computes shingles, cluster tries (also inside big clusters) and node
    // restore with N threads (bq::TaskMgr). The output does not depend on N; default 1 is serial.
    int threads() const { return std::atoi(arguments.at(_threads).c_str()); }
    // Experimental adaptive-parameter variants (defaults keep the current behavior):
    // --adaptiveMode 0: lower minAdyNodes only after an iteration with fewer bicliques than
    //   0.8 x the average per iteration; 1: lower it after every iteration.
    int adaptiveMode() const { return std::atoi(arguments.at(_adaptiveMode).c_str()); }
    // --decreaseFactor: factor applied to minAdyNodes when it is lowered (default 0.8).
    double decreaseFactor() const { return std::atof(arguments.at(_decreaseFactor).c_str()); }
    // --stopGain G: stop after an iteration (not the first) that removed less than G % of the
    //   original edges (default 0: off).
    double stopGain() const { return std::atof(arguments.at(_stopGain).c_str()); }
    // --extractDuplicates 1: before the first iteration, extract every group of nodes with the
    // same adjacency list (degree >= 2, >= 2 nodes, S*C > S+C+2) as one biclique.
    bool extractDuplicates() const { return std::stoi(arguments.at(_extractDuplicates)); }
    // --minS / --minC: only write bicliques with |S| >= minS and |C| >= minC (default 0: all).
    uint32_t minS() const { return static_cast<uint32_t>(std::atoi(arguments.at(_minS).c_str())); }
    uint32_t minC() const { return static_cast<uint32_t>(std::atoi(arguments.at(_minC).c_str())); }
    std::string profile() const { return arguments.at(_profile); }

    //
    void set_file(const std::string& f) { arguments[_file] = optimize() ? f : arguments[_file]; }
    void set_numSignatures(const uint16_t& value) { arguments[_numSignatures] = optimize() ? std::to_string(value) : arguments[_numSignatures]; }
    void set_minClusterSize(const uint32_t& value) { arguments[_minClusterSize] = optimize() ? std::to_string(value) : arguments[_minClusterSize]; }
    void set_bicliqueSize(const uint32_t& value) { arguments[_bicliqueSize] = optimize() ? std::to_string(value) : arguments[_bicliqueSize]; }
    void set_minAdyNodes(const uint32_t& value) { arguments[_minAdyNodes] = optimize() ? std::to_string(value) : arguments[_minAdyNodes]; }
    void set_bsDecrease(const uint16_t& value) { arguments[_bsDecrease] = optimize() ? std::to_string(value) : arguments[_bsDecrease]; }
    void set_shingleSize(const uint32_t& value) { arguments[_shingleSize] = optimize() ? std::to_string(value) : arguments[_shingleSize]; }
    void set_threshold(const uint32_t& value) { arguments[_threshold] = optimize() ? std::to_string(value) : arguments[_threshold]; }
    void set_lowerBound(const uint32_t& value) { arguments[_lowerBound] = optimize() ? std::to_string(value) : arguments[_lowerBound]; }

    AttrMgr(const AttrMgr&) = delete;
    AttrMgr& operator=(const AttrMgr&) = delete;
  
  private:
    AttrMgr() = default;
    ~AttrMgr() = default;

    //default params id
    //std::string _optimize = "optimize";
    std::string _file = "file";
    std::string _numSignatures = "numSignatures";
    std::string _minClusterSize = "minClusterSize";
    std::string _bicliqueSize = "bicliqueSize";
    std::string _minAdyNodes = "minAdyNodes";
    std::string _bsDecrease = "bsDecrease";
    std::string _shingleSize = "shingleSize";
    std::string _selfLoop = "selfLoop";
    std::string _threshold = "threshold";
    std::string _weighted = "weighted";
    std::string _maxIterations = "maxIterations";
    std::string _useDelta = "useDelta";
    std::string _saveTxt = "saveTxt";
    std::string _saveBin = "saveBin";
    std::string _adaptive = "adaptive";
    //new
    std::string _lowerBound = "lowerBound";
    std::string _upperBound = "upperBound";
    std::string _seed = "seed";
    std::string _threads = "threads";
    std::string _adaptiveMode = "adaptiveMode";
    std::string _decreaseFactor = "decreaseFactor";
    std::string _stopGain = "stopGain";
    std::string _extractDuplicates = "extractDuplicates";
    std::string _minS = "minS";
    std::string _minC = "minC";
    std::string _profile = "profile";
    std::unordered_set<std::string> _given;  // options passed on the command line

    std::unordered_map<std::string, std::string> arguments {
        {_file, ""}, 
        {_numSignatures, "2"},
        {_shingleSize, "1"},

        {_minClusterSize, "50"},    //used
        {_bicliqueSize, "1000"},    //optimized
        {_minAdyNodes, "10"},       //optimized
        {_bsDecrease, "100"},       //not used in optimize
        //
        {_selfLoop, "0"}, //boolean
        {_threshold, "200"},
        {_weighted, "0"}, //boolean
        {_maxIterations, "10"},

        //
        {_adaptive, "1"},  //boolean
        {_lowerBound, "80"},
        {_upperBound, "100"},
        {_useDelta, "0"},   //boolean
        {_saveTxt, "0"},   //boolean
        {_saveBin, "1"},   //boolean
        {_seed, "-1"},     //-1: time-based seed (original behavior)
        {_threads, "1"},   //1: serial
        {_adaptiveMode, "0"},
        {_decreaseFactor, "0.8"},
        {_stopGain, "0"},
        {_extractDuplicates, "0"},  //boolean
        {_minS, "0"},
        {_minC, "0"},
        {_profile, "balanced"}
    };
};

#endif