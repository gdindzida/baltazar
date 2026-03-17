#define BALTAZAR_PROFILELOG

#include "../core_parallel.hpp"
#include "../core_serial.hpp"
#include "../multithreaded_profiling.hpp"

#include <benchmark/benchmark.h>
#include <chrono>
#include <filesystem>
#include <thread>

namespace baltazar {

constexpr size_t numberOfIterations = 1;
constexpr size_t numberOfLoops = 1000;
constexpr size_t numberOfThreads = 8;

class TaskA {
public:
  double operator()(int firstInput, float secondInput) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return static_cast<double>(firstInput) + static_cast<double>(secondInput);
  }
};

class TaskB {
public:
  TaskB(int input) : m_value(input) {}

  int operator()() const {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return m_value;
  }

private:
  int m_value;
};

class TaskC {
public:
  TaskC(float input) : m_value(input) {}

  float operator()() const {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return m_value;
  }

private:
  float m_value;
};

struct MyDataType {
  int someNum;
  int someOtherNum;
};

class TaskD {
public:
  std::array<int, 2> operator()(MyDataType firstInput,
                                // NOLINTNEXTLINE
                                std::string secondInput) {
    assert(secondInput == "mystring");
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return {firstInput.someNum, firstInput.someOtherNum};
  }
};

class TaskE {
public:
  // NOLINTNEXTLINE
  TaskE(int firstInput, int secondInput)
      : m_firstValue(firstInput), m_secondValue(secondInput) {}

  MyDataType operator()() {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return {m_firstValue, m_secondValue};
  }

private:
  int m_firstValue;
  int m_secondValue;
};

class TaskF {
public:
  std::string operator()() {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return "mystring";
  }
};

class TaskG {
public:
  double operator()(double firstInput, std::array<int, 2> secondInput) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    m_sum += firstInput + static_cast<double>(secondInput[0] + secondInput[1]);
    return m_sum;
  }

  void set(double value) { m_sum = value; }

private:
  double m_sum{0.0};
};

namespace fs = std::filesystem;

fs::path getNewLogPath() {
  fs::path logDir = fs::current_path() / "logs";
  if (!fs::exists(logDir)) {
    fs::create_directory(logDir);
  }

  auto now = std::chrono::system_clock::now();
  std::time_t now_c = std::chrono::system_clock::to_time_t(now);

  std::stringstream stringStream;
  stringStream << std::put_time(std::localtime(&now_c), "%Y-%m-%d_%H-%M-%S");

  std::string filename = "log_" + stringStream.str() + ".txt";

  fs::path logFile = logDir / filename;

  return logFile;
}

// NOLINTNEXTLINE
static void BM_RunSerial(benchmark::State &state) {
  std::map<std::string, size_t> indexMap{{"nodeA", 1},
                                         {"nodeB", 2},
                                         {"nodeC", 3},
                                         {"nodeD", 4},
                                         // NOLINTNEXTLINE
                                         {"nodeE", 5},
                                         // NOLINTNEXTLINE
                                         {"nodeF", 6},
                                         // NOLINTNEXTLINE
                                         {"nodeG", 7}};
  constexpr size_t nodeListSize = 7;
  dag::NodeList<nodeListSize> nodeList{};
  constexpr int inputB = 2;
  constexpr float inputC = 3.F;
  static constexpr int firstInputE = 2;
  static constexpr int secondInputE = 6;
  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{firstInputE, secondInputE};
  TaskF taskF;
  TaskG taskG;

  static dag::Node<2, TaskA> nodeA{taskA, indexMap["nodeA"]};
  // NOLINTNEXTLINE
  nodeA.setPriority(10);
  static dag::Node<0, TaskB> nodeB{taskB, indexMap["nodeB"]};
  // NOLINTNEXTLINE
  nodeB.setPriority(20);
  static dag::Node<0, TaskC> nodeC{taskC, indexMap["nodeC"]};
  nodeC.setPriority(3);
  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  static dag::Node<2, TaskD> nodeD{taskD, indexMap["nodeD"]};
  // NOLINTNEXTLINE
  nodeD.setPriority(6);
  static dag::Node<0, TaskE> nodeE{taskE, indexMap["nodeE"]};
  // NOLINTNEXTLINE
  nodeE.setPriority(7);
  static dag::Node<0, TaskF> nodeF{taskF, indexMap["nodeF"]};
  // NOLINTNEXTLINE
  nodeF.setPriority(9);
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  static dag::Node<2, TaskG> nodeG{taskG, indexMap["nodeG"]};
  taskG.set(0.0);
  nodeG = {taskG, indexMap["nodeG"]};
  nodeG.setPriority(4);
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  nodeList.sortNodes(dag::SortType::DepthOrPriority);

  std::atomic<bool> stopFlag{false};

#ifdef BALTAZAR_PROFILELOG
  fs::path logPath = getNewLogPath();
  std::ofstream out(logPath);
  if (!out) {
    std::cerr << "Failed to create log file: " << logPath << "\n";
    return;
  }

  constexpr size_t logQueueSize = 100;
  core::SerialCoreRunner<core::MultiThreadedCoreProfiler<logQueueSize>> runner{
      &out, true};
  // core::SerialCoreRunner<core::SingleThreadedCoreProfiler<100>>
  // runner{&out,
  //                                                                      true};
  // core::SerialCoreRunner runner;
#else
  core::SerialCoreRunner runner;
#endif

  // NOLINTNEXTLINE
  for (auto _ : state) {
    runner.runNodeListSerialNTimes(nodeList, stopFlag, numberOfLoops);
  }
}
// NOLINTNEXTLINE
BENCHMARK(BM_RunSerial)
    ->Unit(benchmark::kMillisecond)
    ->Iterations(numberOfIterations);

// NOLINTNEXTLINE
static void BM_RunParallel(benchmark::State &state) {
  std::map<std::string, size_t> indexMap{{"nodeA", 1},
                                         {"nodeB", 2},
                                         {"nodeC", 3},
                                         {"nodeD", 4},
                                         // NOLINTNEXTLINE
                                         {"nodeE", 5},
                                         // NOLINTNEXTLINE
                                         {"nodeF", 6},
                                         // NOLINTNEXTLINE
                                         {"nodeG", 7}};
  constexpr size_t nodeListSize = 7;
  constexpr int inputB = 2;
  constexpr float inputC = 3.F;
  static constexpr int firstInputE = 2;
  static constexpr int secondInputE = 6;
  dag::NodeList<nodeListSize> nodeList{};
  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{firstInputE, secondInputE};
  TaskF taskF;
  TaskG taskG;

  static dag::Node<2, TaskA> nodeA{taskA, indexMap["nodeA"]};
  // NOLINTNEXTLINE
  nodeA.setPriority(10);
  static dag::Node<0, TaskB> nodeB{taskB, indexMap["nodeB"]};
  // NOLINTNEXTLINE
  nodeB.setPriority(20);
  static dag::Node<0, TaskC> nodeC{taskC, indexMap["nodeC"]};
  nodeC.setPriority(3);
  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  static dag::Node<2, TaskD> nodeD{taskD, indexMap["nodeD"]};
  // NOLINTNEXTLINE
  nodeD.setPriority(6);
  static dag::Node<0, TaskE> nodeE{taskE, indexMap["nodeE"]};
  // NOLINTNEXTLINE
  nodeE.setPriority(7);
  static dag::Node<0, TaskF> nodeF{taskF, indexMap["nodeF"]};
  // NOLINTNEXTLINE
  nodeF.setPriority(9);
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  static dag::Node<2, TaskG> nodeG{taskG, indexMap["nodeG"]};
  taskG.set(0.0);
  nodeG = {taskG, indexMap["nodeG"]};
  nodeG.setPriority(4);
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  nodeList.sortNodes(dag::SortType::DepthOrPriority);

  std::atomic<bool> stopFlag{false};
  constexpr size_t threadPoolQueueSize = 10;
  threadPool::ThreadPool<numberOfThreads, threadPoolQueueSize> tPool{};

#ifdef BALTAZAR_PROFILELOG
  fs::path logPath = getNewLogPath();
  std::ofstream out(logPath);
  if (!out) {
    std::cerr << "Failed to create log file: " << logPath << "\n";
    return;
  }

  constexpr size_t logQueueSize = 100;
  core::ParallelCoreRunner<core::MultiThreadedCoreProfiler<logQueueSize>>
      runner{&out, true};
  // core::ParallelCoreRunner<core::SingleThreadedCoreProfiler<100>>
  // runner{&out,
  //                                                                        true};
  // core::ParallelCoreRunner runner;
#else
  core::ParallelCoreRunner runner;
#endif

  // NOLINTNEXTLINE
  for (auto _ : state) {
    runner.runNodeListParallelNTimes(nodeList, tPool, stopFlag, numberOfLoops);
  }
}
// NOLINTNEXTLINE
BENCHMARK(BM_RunParallel)
    ->Unit(benchmark::kMillisecond)
    ->Iterations(numberOfIterations);

} // namespace baltazar

// NOLINTNEXTLINE
BENCHMARK_MAIN();
