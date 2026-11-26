// Shared timing scaffold for the PerfBench referee audit harnesses.
// Pre-registered before any audit timing: one untimed warm-up batch, then 7 timed
// batches; the reported value is the median batch divided by its repetitions.
// Output is PerfPilot's generic JSON contract on stdout and nothing else.
#pragma once

#include <fcntl.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace pp {

inline void escape(const void* p) { asm volatile("" : : "g"(p) : "memory"); }

// Sends fd 1 to /dev/null while alive, so library output cannot corrupt the JSON line.
class QuietStdout {
 public:
  QuietStdout() {
    std::fflush(stdout);
    saved_ = dup(1);
    int null_fd = open("/dev/null", O_WRONLY);
    dup2(null_fd, 1);
    close(null_fd);
  }
  ~QuietStdout() {
    std::fflush(stdout);
    dup2(saved_, 1);
    close(saved_);
  }

 private:
  int saved_;
};

struct Result {
  long long median_ns = 0;
  std::vector<long long> batches_ns;
};

template <class Body>
Result measure(long repetitions, Body&& body) {
  constexpr int kBatches = 7;
  body(repetitions);  // untimed warm-up batch
  Result result;
  for (int batch = 0; batch < kBatches; ++batch) {
    auto start = std::chrono::steady_clock::now();
    body(repetitions);
    auto stop = std::chrono::steady_clock::now();
    result.batches_ns.push_back(
        std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start).count());
  }
  std::vector<long long> sorted = result.batches_ns;
  std::sort(sorted.begin(), sorted.end());
  result.median_ns = sorted[kBatches / 2];
  return result;
}

inline int emit(const char* name, long repetitions, const Result& result) {
  std::printf("{\"benchmark\":\"%s\",\"elapsed_ns\":%lld,\"repetitions\":%ld,\"batches_ns\":[",
              name, result.median_ns, repetitions);
  for (size_t i = 0; i < result.batches_ns.size(); ++i) {
    std::printf("%s%lld", i ? "," : "", result.batches_ns[i]);
  }
  std::printf("]}\n");
  return result.median_ns > 0 ? 0 : 1;
}

}  // namespace pp
