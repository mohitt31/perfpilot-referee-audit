// pb-003 simdjson #721: branchless element::type(). Body is the numbers_type_scan
// workload the PR describes, written against the API present at the baseline commit.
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
        dom::element_type actual_type = e.type();
        if (actual_type != dom::element_type::DOUBLE) { bad = true; break; }
        double x;
        e.get<double>().tie(x, error);
        container.push_back(x);
      }
      pp::escape(container.data());
    }
  });
  if (bad) { std::cerr << "found a node that is not a number\n"; return 2; }
  return pp::emit("simdjson_numbers_type_scan", repetitions, result);
}
