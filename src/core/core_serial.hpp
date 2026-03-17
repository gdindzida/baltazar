#ifndef BALTAZAR_CORE_SERIAL_HPP
#define BALTAZAR_CORE_SERIAL_HPP

#include "../core/profiling.hpp"
#include "../dag/dag.hpp"
#include <atomic>
#include <cassert>
#include <type_traits>

#ifdef BALTAZAR_PROFILELOG
#include <chrono>
#endif

namespace baltazar::core {

/**
 * @brief Serial execution engine for DAG-based workloads.
 *
 * This runner executes a @ref dag::NodeList sequentially in the order
 * provided by the node list. Dependency correctness is assumed to be
 * ensured by prior topological sorting of the DAG.
 *
 * @tparam PROFILER_TYPE Profiler implementation type. Defaults to
 *         @ref NullProfiler.
 */
template <typename PROFILER_TYPE = NullProfiler> class SerialCoreRunner {
public:
  /**
   * @brief Constructs a SerialCoreRunner.
   *
   * @param stream Output stream used by the profiler.
   * @param profilerOn Enables or disables profiling.
   *
   * @note If PROFILER_TYPE is not NullProfiler, @p stream must not be null.
   */
  SerialCoreRunner(std::ofstream *stream = nullptr, bool profilerOn = false)
      : m_profiler(stream, profilerOn) {
    if constexpr (!std::is_same_v<std::decay_t<PROFILER_TYPE>, NullProfiler>) {
      assert(stream != nullptr && "Profiler object provided is null.");
    }
  }

  /**
   * @brief Executes a node list once, serially.
   *
   * Nodes are executed one after another in the order they appear in
   * the node list. Each node is run immediately, and its completion is
   * recorded before proceeding to the next node.
   *
   * @tparam NUM_OF_NODES Number of nodes in the DAG.
   *
   * @param nodes DAG node list to execute.
   * @param stopFlag External flag used to interrupt execution.
   */
  template <size_t NUM_OF_NODES>
  void runNodeListSerialOnce(dag::NodeList<NUM_OF_NODES> &nodes,
                             std::atomic<bool> &stopFlag) {
    for (size_t nodeIndex = 0; nodeIndex < nodes.getNumberOfNodes();
         nodeIndex++) {
      dag::INode *currentNode = nodes.getNodeAt(nodeIndex);

#ifdef BALTAZAR_PROFILELOG
      threadPool::ThreadJob job{};
      job._task = currentNode;
      job._id = nodeIndex;
      job._shouldSyncWhenDone = true;
      job._scheduledTimePoint = std::chrono::steady_clock::now();
      job._startedTimePoint = job._scheduledTimePoint;
      job._threadId = 0;
#endif

      currentNode->run();
      currentNode->setDone();

#ifdef BALTAZAR_PROFILELOG
      job._endedTimePoint = std::chrono::steady_clock::now();
      job._syncedTimePoint = job._endedTimePoint;
      m_profiler.logJob(job);
#endif

      if (stopFlag) {
        break;
      }
    }

    m_waveNumber++;
  }

  /**
   * @brief Executes a node list multiple times, serially.
   *
   * Each iteration represents one execution wave of the DAG.
   *
   * @tparam NUM_OF_NODES Number of nodes in the DAG.
   *
   * @param nodes DAG node list to execute.
   * @param stopFlag External stop flag.
   * @param n Number of execution iterations.
   */
  template <size_t NUM_OF_NODES>
  void runNodeListSerialNTimes(dag::NodeList<NUM_OF_NODES> &nodes,
                               std::atomic<bool> &stopFlag, size_t n) {
#ifdef BALTAZAR_PROFILELOG
    auto startRunTimePoint = std::chrono::steady_clock::now();
#endif
    for (int iter = 0; iter < n; iter++) {
#ifdef BALTAZAR_PROFILELOG
      auto startTimePoint = std::chrono::steady_clock::now();
#endif

      runNodeListSerialOnce(nodes, stopFlag);

#ifdef BALTAZAR_PROFILELOG
      auto endTimePoint = std::chrono::steady_clock::now();

      m_profiler.logWave(
          std::chrono::duration_cast<microsecs>(endTimePoint - startTimePoint),
          m_waveNumber);
#endif

      if (stopFlag) {
        break;
      }
    }
#ifdef BALTAZAR_PROFILELOG
    auto endRunTimePoint = std::chrono::steady_clock::now();
    m_profiler.logRun(std::chrono::duration_cast<microsecs>(endRunTimePoint -
                                                            startRunTimePoint));
#endif
  }

  /**
   * @brief Continuously executes a node list until stopped.
   *
   * The DAG is executed repeatedly in serial waves until the stop flag
   * becomes true.
   *
   * @tparam NUM_OF_NODES Number of nodes in the DAG.
   *
   * @param nodes DAG node list to execute.
   * @param stopFlag External stop flag.
   */
  template <size_t NUM_OF_NODES>
  void runNodeListSerialLoop(dag::NodeList<NUM_OF_NODES> &nodes,
                             std::atomic<bool> &stopFlag) {
#ifdef BALTAZAR_PROFILELOG
    auto startRunTimePoint = std::chrono::steady_clock::now();
#endif
    while (!stopFlag) {
#ifdef BALTAZAR_PROFILELOG
      auto startTimePoint = std::chrono::steady_clock::now();
#endif

      runNodeListSerialOnce(nodes, stopFlag);

#ifdef BALTAZAR_PROFILELOG
      auto endTimePoint = std::chrono::steady_clock::now();

      m_profiler.logWave(
          std::chrono::duration_cast<microsecs>(endTimePoint - startTimePoint),
          m_waveNumber);
#endif
    }
#ifdef BALTAZAR_PROFILELOG
    auto endRunTimePoint = std::chrono::steady_clock::now();
    m_profiler.logRun(std::chrono::duration_cast<microsecs>(endRunTimePoint -
                                                            startRunTimePoint));
#endif
  }

private:
  size_t m_waveNumber{0};
  PROFILER_TYPE m_profiler;
};

/**
 * @brief Deduction guide for SerialCoreRunner.
 */
SerialCoreRunner() -> SerialCoreRunner<NullProfiler>;

} // namespace baltazar::core

#endif // BALTAZAR_CORE_SERIAL_HPP
