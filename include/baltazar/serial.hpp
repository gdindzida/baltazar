#ifndef BALTAZAR_SERIAL_CORE_API
#define BALTAZAR_SERIAL_CORE_API

#include "../../src/core/core_serial.hpp"

namespace baltazar {

/**
 * @brief Serial DAG execution runner.
 *
 * Executes a DAG sequentially on the calling thread while
 * respecting node dependencies.
 *
 * Supports optional profiling through a configurable
 * profiler implementation.
 *
 * @tparam PROFILER_TYPE Profiler implementation used during execution.
 *         Defaults to core::NullProfiler.
 *
 * @see core::SerialCoreRunner
 * @see SingleThreadedCoreProfiler
 */
template <typename PROFILER_TYPE = core::NullProfiler>
using SerialCoreRunner = core::SerialCoreRunner<PROFILER_TYPE>;

/**
 * @brief Synchronous, single-threaded profiler.
 *
 * Logs profiling information directly from the execution thread.
 * Suitable for serial execution and debugging.
 *
 * @tparam QUEUE_SIZE Number of job entries written before flushing
 *         the output stream.
 *
 * @see core::SingleThreadedCoreProfiler
 * @see SerialCoreRunner
 */
template <size_t QUEUE_SIZE>
using SingleThreadedCoreProfiler = core::SingleThreadedCoreProfiler<QUEUE_SIZE>;

} // namespace baltazar

#endif
