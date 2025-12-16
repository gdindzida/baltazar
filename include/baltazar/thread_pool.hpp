#ifndef BALTAZAR_THREAD_POOL_API
#define BALTAZAR_THREAD_POOL_API

#include "../../src/thread_pool/thread_pool.hpp"
#include "../../src/thread_pool/thread_task.hpp"

namespace baltazar {

/**
 * @brief Interface for a task that can be executed by a thread pool.
 *
 * Implement this interface for any unit of work you want to schedule
 * in the thread pool.
 *
 * @see threadPool::IThreadTask
 */
using IThreadTask = threadPool::IThreadTask;

/**
 * @brief Thread pool for parallel task execution.
 *
 * Provides a fixed number of worker threads and a bounded task queue.
 * Tasks are scheduled using IThreadTask objects.
 *
 * @tparam THREAD_NUM Number of worker threads in the pool.
 * @tparam MAX_QUEUE_SIZE Maximum number of queued tasks.
 *
 * @see threadPool::ThreadPool
 * @see IThreadTask
 */
template <size_t THREAD_NUM, size_t MAX_QUEUE_SIZE>
using ThreadPool = threadPool::ThreadPool<THREAD_NUM, MAX_QUEUE_SIZE>;

} // namespace baltazar

#endif
