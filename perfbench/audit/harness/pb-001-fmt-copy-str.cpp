// pb-001 fmt #2477: format_to_n(char*) stages output in a non-const char array and
// flushes it through copy_str<char>(char*, char*, char*). The fix lets that call reach
// the memcpy overload. Workload: format a 4 KiB string into a char buffer.
#include <fmt/format.h>

#include <string>

#include "pp_harness.h"

int main() {
  const std::string payload(4096, 'x');
  static char out[8192];
  const long repetitions = 200000;
  auto result = pp::measure(repetitions, [&](long n) {
    for (long i = 0; i < n; ++i) {
      auto r = fmt::format_to_n(out, sizeof(out), "{}", payload);
      pp::escape(r.out);
    }
  });
  return pp::emit("fmt_format_to_n_4k_string", repetitions, result);
}
