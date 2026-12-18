#ifndef BQ_TASK_MGR_HPP
#define BQ_TASK_MGR_HPP

// Minimal task manager with the same usage as dft::ng::TaskMgr in Fusion Compiler
// (nwtn/src/dft/ng/dftTaskMgr.h): submit routines, then run() blocks until all are done.
//
//   TaskMgr mgr(threads);
//   for (...) mgr.submit([&, i] { work(i); });
//   mgr.run();
//
// Routines are started in submission order. With maxThreads <= 1 they run serially on
// the calling thread. Only the standard library is used (std::thread, std::atomic).

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <functional>
#include <thread>
#include <vector>

namespace bq {

class TaskMgr
{
  public:
    using RoutineType = std::function<void(void)>;

    explicit TaskMgr(unsigned maxThreads = 1) : _maxThreads(maxThreads > 0 ? maxThreads : 1) { }

    unsigned maxThreads(void) const { return _maxThreads; }

    void submit(RoutineType routine) { _tasks.push_back(std::move(routine)); }

    // Runs every submitted routine and clears the queue. Returns false if there was nothing to run.
    bool run(void)
    {
      if (_tasks.empty()) {
        return false;
      }
      const size_t workers = std::min<size_t>(_maxThreads, _tasks.size());
      if (workers <= 1) {
        for (auto& task : _tasks) {
          task();
        }
      } else {
        std::atomic<size_t> next{0};
        auto worker = [this, &next] {
          for (size_t i = next.fetch_add(1); i < _tasks.size(); i = next.fetch_add(1)) {
            _tasks[i]();
          }
        };
        std::vector<std::thread> pool;
        pool.reserve(workers - 1);
        for (size_t w = 1; w < workers; ++w) {
          pool.emplace_back(worker);
        }
        worker();  // the calling thread works too
        for (auto& t : pool) {
          t.join();
        }
      }
      _tasks.clear();
      return true;
    }

    // Splits [0, n) into about maxThreads contiguous ranges and submits body(begin, end) for each.
    // body is copied into every task, so a temporary lambda may be passed.
    void submitRanges(size_t n, std::function<void(size_t, size_t)> body)
    {
      const size_t parts = std::max<size_t>(1, std::min<size_t>(_maxThreads, n));
      const size_t chunk = (n + parts - 1) / parts;
      for (size_t b = 0; b < n; b += chunk) {
        const size_t e = std::min(n, b + chunk);
        submit([body, b, e] { body(b, e); });
      }
    }

  private:
    unsigned _maxThreads = 1;
    std::vector<RoutineType> _tasks;
};

}  // namespace bq

#endif  // BQ_TASK_MGR_HPP
