#ifndef BALTAZAR_CORE_PARALLEL_HPP
#define BALTAZAR_CORE_PARALLEL_HPP

#include "../core/profiling.hpp"
#include "../dag/dag.hpp"
#include "../thread_pool/thread_pool.hpp"
#include <array>
#include <atomic>

#ifdef BALTAZAR_PROFILELOG
#include <chrono>
#endif
namespace baltazar::core {

/**
 * @brief Parallel execution engine for DAG-based workloads.
 *
 * This class coordinates execution of a @ref dag::NodeList using a
 * @ref threadPool::ThreadPool. Nodes are scheduled once their dependencies
 * are satisfied and may be executed repeatedly in waves or loops.
 *
 * Optional profiling support allows fine-grained timing of task execution
 * and synchronization.
 *
 * @tparam ProfilerType Profiler implementation type. Defaults to
 *         @ref NullProfiler.
 */
template <typename ProfilerType = NullProfiler> class ParallelCoreRunner {
public:
  /**
   * @brief Constructs a ParallelCoreRunner.
   *
   * @param stream Output stream used by the profiler.
   * @param profilerOn Enables or disables profiling.
   *
   * @note If ProfilerType is not NullProfiler, @p stream must not be null.
   */
  ParallelCoreRunner(std::ofstream *stream = nullptr, bool profilerOn = false)
      : m_profiler(stream, profilerOn) {
    if constexpr (!std::is_same_v<std::decay_t<ProfilerType>, NullProfiler>) {
      assert(stream != nullptr && "Profiler object provided is null.");
    }
  }

  /**
   * @brief Executes a node list once in parallel.
   *
   * Nodes are scheduled when all their dependencies have completed.
   * Execution continues until all nodes have completed or the stop flag
   * is raised.
   *
   * @tparam NUM_OF_NODES Number of nodes in the DAG.
   * @tparam NUMBER_OF_THREADS Number of worker threads in the thread pool.
   * @tparam TASK_BUFFER_SIZE Thread pool task buffer capacity.
   *
   * @param nodes DAG node list to execute.
   * @param tPool Thread pool used for execution.
   * @param stopFlag External flag used to interrupt execution.
   * @param profiler Optional profiler override (currently unused).
   */
  template <size_t NUM_OF_NODES, size_t NUMBER_OF_THREADS,
            size_t TASK_BUFFER_SIZE>
  void runNodeListParallelOnce(
      dag::NodeList<NUM_OF_NODES> &nodes,
      threadPool::ThreadPool<NUMBER_OF_THREADS, TASK_BUFFER_SIZE> &tPool,
      std::atomic<bool> &stopFlag, ICoreProfiler *profiler = nullptr) {

    std::array<bool, NUM_OF_NODES> doneFlags{};
    std::array<bool, NUM_OF_NODES> scheduledFlags{};

    for (size_t nodeIndex = 0; nodeIndex < nodes.getNumberOfNodes();
         nodeIndex++) {
      nodes.getNodeAt(nodeIndex)->reset();
    }

    size_t numberOfTasksDone = 0;
    while (!stopFlag && (numberOfTasksDone < nodes.getNumberOfNodes())) {
      for (size_t nodeIndex = 0; nodeIndex < nodes.getNumberOfNodes();
           nodeIndex++) {
        dag::INode *node = nodes.getNodeAt(nodeIndex);
        if (node->isReady() && !doneFlags[nodeIndex] &&
            !scheduledFlags[nodeIndex]) {
          tPool.scheduleTask({node, nodeIndex, true});
          scheduledFlags[nodeIndex] = true;
        }

        if (stopFlag) {
          break;
        }
      }

      if (stopFlag) {
        break;
      }

      utils::Optional<threadPool::ThreadJob> doneJob =
          tPool.tryGetNextDoneTask();

      while (doneJob.has_value()) {
        dag::INode *doneNode =
            dynamic_cast<dag::INode *>(doneJob.value()._task);
        doneNode->setDone();
        doneFlags[doneJob.value()._id] = true;
        numberOfTasksDone++;

#ifdef BALTAZAR_PROFILELOG
        doneJob.value()._syncedTimePoint = std::chrono::steady_clock::now();

        m_profiler.logJob(doneJob.value());
#endif

        doneJob = tPool.tryGetNextDoneTask();
      }
    }

    m_waveNumber++;
  }

  /**
   * @brief Executes a node list multiple times.
   *
   * Each iteration represents a single execution wave of the DAG.
   *
   * @param nodes DAG node list.
   * @param tPool Thread pool used for execution.
   * @param stopFlag External stop flag.
   * @param n Number of iterations.
   * @param profiler Optional profiler override (currently unused).
   */
  template <size_t NUM_OF_NODES, size_t NUMBER_OF_THREADS,
            size_t TASK_BUFFER_SIZE>
  void runNodeListParallelNTimes(
      dag::NodeList<NUM_OF_NODES> &nodes,
      threadPool::ThreadPool<NUMBER_OF_THREADS, TASK_BUFFER_SIZE> &tPool,
      std::atomic<bool> &stopFlag, size_t n,
      ICoreProfiler *profiler = nullptr) {
#ifdef BALTAZAR_PROFILELOG
    auto startRunTimePoint = std::chrono::steady_clock::now();
#endif
    for (int iter = 0; iter < n; iter++) {
#ifdef BALTAZAR_PROFILELOG
      auto startTimePoint = std::chrono::steady_clock::now();
#endif

      runNodeListParallelOnce(nodes, tPool, stopFlag);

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
   * This function repeatedly executes the DAG in waves until the stop flag
   * becomes true.
   *
   * @param nodes DAG node list.
   * @param tPool Thread pool used for execution.
   * @param stopFlag External stop flag.
   * @param profiler Optional profiler override (currently unused).
   */
  template <size_t NUM_OF_NODES, size_t NUMBER_OF_THREADS,
            size_t TASK_BUFFER_SIZE>
  void runNodeListParallelLoop(
      dag::NodeList<NUM_OF_NODES> &nodes,
      threadPool::ThreadPool<NUMBER_OF_THREADS, TASK_BUFFER_SIZE> &tPool,
      std::atomic<bool> &stopFlag, ICoreProfiler *profiler = nullptr) {
#ifdef BALTAZAR_PROFILELOG
    auto startRunTimePoint = std::chrono::steady_clock::now();
#endif
    while (!stopFlag) {
#ifdef BALTAZAR_PROFILELOG
      auto startTimePoint = std::chrono::steady_clock::now();
#endif

      runNodeListParallelOnce(nodes, tPool, stopFlag);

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

private:
  size_t m_waveNumber{0};
  ProfilerType m_profiler;
};

/**
 * @brief Deduction guide for ParallelCoreRunner.
 */
ParallelCoreRunner() -> ParallelCoreRunner<NullProfiler>;

} // namespace baltazar::core

#endif // BALTAZAR_CORE_PARALLEL_HPP
