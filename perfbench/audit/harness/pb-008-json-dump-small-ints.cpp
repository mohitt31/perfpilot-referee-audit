// pb-008 nlohmann/json #1411: dump_integer. Workload mirrors the benchmark the PR added:
// dump an array of small signed integers (fixed seed, 100k values in [-1000, 1000]).
#include <random>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"
#include "pp_harness.h"

int main() {
  std::mt19937 rng(20261126);
  std::uniform_int_distribution<int> dist(-1000, 1000);
  std::vector<int> values(100000);
  for (auto& v : values) v = dist(rng);
  const nlohmann::json document = values;
  const long repetitions = 25;
  auto result = pp::measure(repetitions, [&](long n) {
    for (long i = 0; i < n; ++i) {
      std::string text = document.dump();
      pp::escape(text.data());
    }
  });
  return pp::emit("json_dump_small_signed_ints", repetitions, result);
}
