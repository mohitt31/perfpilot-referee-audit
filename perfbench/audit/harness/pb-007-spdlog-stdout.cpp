// pb-007 spdlog #196: stdout sink via fwrite instead of std::cout. Workload: one
// formatted info message per operation through stdout_sink_mt (as in the PR's message).
// Sink output goes to /dev/null so only the JSON line reaches stdout.
#include <memory>

#include "pp_harness.h"
#include "spdlog/spdlog.h"

int main() {
  const long repetitions = 50000;
  pp::Result result;
  {
    pp::QuietStdout quiet;
    auto sink = std::make_shared<spdlog::sinks::stdout_sink_mt>();
    spdlog::logger logger("pp", sink);
    result = pp::measure(repetitions, [&](long n) {
      for (long i = 0; i < n; ++i) {
        logger.info("spdlog message #{}: This is some text for your pleasure", i);
      }
    });
  }
  return pp::emit("spdlog_stdout_sink_info", repetitions, result);
}
