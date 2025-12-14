#include "../thread_pool.hpp"

#include <benchmark/benchmark.h>
#include <chrono>
#include <random>
#include <thread>

namespace baltazar {

constexpr size_t numberOfIterations = 10;
constexpr size_t numberOfTasks = 200;
constexpr size_t baseMilliseconds = 10;
constexpr size_t jitterMilliseconds = 5;
constexpr size_t numberOfThreads = 8;

struct BenchmarkData {
  int _baseMilliseconds;
  int _jitterMilliseconds;
};

// NOLINTNEXTLINE
int waitRandom(const int baseMs, const int jitterMs) {
  std::random_device randomDevice;
  std::mt19937 gen(static_cast<int>(randomDevice()));
  std::uniform_int_distribution dist(0, jitterMs);

  const int delay = baseMs + dist(gen);

  std::this_thread::sleep_for(std::chrono::milliseconds(delay));

  return 0;
}

class TestThreadTask final : public threadPool::IThreadTask {
public:
  explicit TestThreadTask(void *ctx, size_t identifier)
      : m_context(ctx), m_identifier(identifier) {};

  TestThreadTask(const TestThreadTask &) = default;
  TestThreadTask(TestThreadTask &&) noexcept = default;
  ~TestThreadTask() override = default;

  TestThreadTask &operator=(const TestThreadTask &) = default;
  TestThreadTask &operator=(TestThreadTask &&other) noexcept = default;

  void run() const override { helperTaskFunction(m_context); }
  [[nodiscard]] size_t getIdentifier() const override { return m_identifier; }

private:
  static void helperTaskFunction(void *context) {
    if (context == nullptr) {
      return;
    }
    const auto *const benchmarkData = static_cast<BenchmarkData *>(context);
    waitRandom(benchmarkData->_baseMilliseconds,
               benchmarkData->_jitterMilliseconds);
  }

  void *m_context;
  size_t m_identifier;
};

// NOLINTNEXTLINE
static void BM_RunSerial(benchmark::State &state) {

  auto myFunc = [] {
    for (int i = 0; i < numberOfTasks; i++) {
      waitRandom(baseMilliseconds, jitterMilliseconds);
    }
    return 0;
  };

  // NOLINTNEXTLINE
  for (auto _ : state) {
    benchmark::DoNotOptimize(myFunc());
  }
}
// NOLINTNEXTLINE
BENCHMARK(BM_RunSerial)
    ->Unit(benchmark::kMillisecond)
    ->Iterations(numberOfIterations);

// NOLINTNEXTLINE
static void BM_RunParallel(benchmark::State &state) {

  threadPool::ThreadPool<numberOfThreads, 30> tpool{};

  auto myFunc = [&tpool] {
    BenchmarkData data{baseMilliseconds, jitterMilliseconds};
    const int threadId = 13;
    TestThreadTask task{&data, threadId};

    for (int i = 0; i < numberOfTasks; i++) {
      tpool.scheduleTask({&task, 0, false});
    }
    std::atomic stop{false};
    tpool.waitForAllTasks(stop);

    return 0;
  };

  // NOLINTNEXTLINE
  for (auto _ : state) {
    benchmark::DoNotOptimize(myFunc());
  }
}
// NOLINTNEXTLINE
BENCHMARK(BM_RunParallel)
    ->Unit(benchmark::kMillisecond)
    ->Iterations(numberOfIterations);

} // namespace baltazar

// NOLINTNEXTLINE
BENCHMARK_MAIN();
