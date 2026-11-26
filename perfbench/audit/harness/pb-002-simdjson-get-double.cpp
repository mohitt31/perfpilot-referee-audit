// pb-002 simdjson #719: get<double>() fast path. Body copied from the repository's own
// numbers_scan benchmark at the baseline commit (benchmark/bench_dom_api.cpp).
#include <iostream>
#include <vector>

#include "pp_harness.h"
#include "simdjson.h"

using namespace simdjson;

int main() {
  dom::parser parser;
  dom::array arr;
  simdjson::error_code error;
  parser.load("jsonexamples/numbers.json").get<dom::array>().tie(arr, error);
  if (error) {
    std::cerr << "could not read jsonexamples/numbers.json as an array\n";
    return 2;
  }
  const long repetitions = 1000;
  bool bad = false;
  auto result = pp::measure(repetitions, [&](long n) {
    for (long i = 0; i < n; ++i) {
      std::vector<double> container;
      for (auto e : arr) {
        double x;
        e.get<double>().tie(x, error);
        if (error) { bad = true; break; }
        container.push_back(x);
      }
      pp::escape(container.data());
    }
  });
  if (bad) { std::cerr << "found a node that is not a number\n"; return 2; }
  return pp::emit("simdjson_numbers_scan", repetitions, result);
}
