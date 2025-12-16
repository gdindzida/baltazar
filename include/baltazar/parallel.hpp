#ifndef BALTAZAR_CORE_PARALLEL_API
#define BALTAZAR_CORE_PARALLEL_API

#include "../../src/core/core_parallel.hpp"
#include "../../src/core/multithreaded_profiling.hpp"

namespace baltazar {

/**
 * @brief Parallel DAG execution runner.
 *
 * Executes a DAG using a thread pool while respecting node dependencies.
 * Supports optional profiling through a configurable profiler type.
 *
 * @tparam PROFILER_TYPE Profiler implementation used during execution.
 *         Defaults to core::NullProfiler.
 *
 * @see core::ParallelCoreRunner
 * @see MultiThreadedCoreProfiler
 */
template <typename PROFILER_TYPE = core::NullProfiler>
using ParallelCoreRunner = core::ParallelCoreRunner<PROFILER_TYPE>;

/**
 * @brief Asynchronous multi-threaded core profiler.
 *
 * Logs profiling data on a dedicated logging thread to minimize
 * interference with execution threads.
 *
 * @tparam QUEUE_SIZE Maximum number of buffered profiling jobs.
 *
 * @see core::MultiThreadedCoreProfiler
 * @see ParallelCoreRunner
 */
template <size_t QUEUE_SIZE>
using MultiThreadedCoreProfiler = core::MultiThreadedCoreProfiler<QUEUE_SIZE>;

} // namespace baltazar

#endif
