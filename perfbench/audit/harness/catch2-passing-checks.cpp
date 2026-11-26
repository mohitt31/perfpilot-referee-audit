// pb-004 / pb-005 / pb-006 Catch2 #937, #1104, #1107: per-assertion overhead of passing
// CHECKs, the workload all three PR authors describe. Default configuration (successful
// results are not reported). Catch's own output is sent to /dev/null.
// Built with -DCATCH_CONFIG_NO_POSIX_SIGNALS: 2017 Catch2 uses SIGSTKSZ as an array size,
// which modern glibc (2.34+) no longer allows; the same switch is used for both commits.
#define CATCH_CONFIG_RUNNER
#include "catch.hpp"
#if __has_include("internal/catch_session.h")
#include "internal/catch_session.h"  // Nov-2017 layout declares Session here
#endif
#include "pp_harness.h"

namespace {
const long kRepetitions = 1000000;
pp::Result g_result;
}  // namespace

TEST_CASE("pp passing checks") {
  g_result = pp::measure(kRepetitions, [](long n) {
    for (long i = 0; i < n; ++i) {
      CHECK(i >= 0);
    }
  });
}

int main() {
  int failures = 0;
  {
    pp::QuietStdout quiet;
    const char* argv[] = {"pp_bench", "-o", "/dev/null"};
    failures = Catch::Session().run(3, const_cast<char**>(argv));
  }
  if (failures != 0) return 2;
  return pp::emit("catch2_passing_checks", kRepetitions, g_result);
}
