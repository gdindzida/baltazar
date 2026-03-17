#ifndef BALTAZAR_THREAD_POOL_HPP
#define BALTAZAR_THREAD_POOL_HPP

#include "../utils/optional.hpp"
#include "thread_task.hpp"
#include "thread_task_queue.hpp"

#include <atomic>
#include <cassert>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <thread>

namespace baltazar::threadPool {

/**
 * @brief Fixed-size thread pool with bounded task queues.
 *
 * This class manages a set of worker threads that execute @ref ThreadJob
 * instances submitted by the user. Tasks may optionally be synchronized
 * upon completion via a dedicated "done" queue.
 *
 * @tparam THREAD_NUM Number of worker threads in the pool.
 * @tparam MAX_QUEUE_SIZE Maximum number of tasks that may be scheduled
 *         or awaiting synchronization.
 *
 * @note This thread pool uses blocking and non-blocking scheduling APIs.
 * @note Task objects are not owned by the thread pool.
 */
template <size_t THREAD_NUM, size_t MAX_QUEUE_SIZE> class ThreadPool {
  std::array<std::thread, THREAD_NUM> m_threads;
  TaskQueue<MAX_QUEUE_SIZE> m_scheduledJobs;
  TaskQueue<MAX_QUEUE_SIZE> m_doneJobs;
  size_t m_numberOfTasks{0};
  size_t m_numberOfRunningTasks{0};
  std::mutex m_mtx;
  std::condition_variable m_addTaskCv;
  std::condition_variable m_finishTaskCv;
  std::condition_variable m_popedTaskCv;
  bool m_stop{false};

public:
  /**
   * @brief Constructs and starts the thread pool.
   *
   * Spawns @p THREAD_NUM worker threads which immediately begin waiting
   * for scheduled tasks.
   */
  explicit ThreadPool() {
    for (int i = 0; i < THREAD_NUM; i++) {
      m_threads[i] = std::thread([this, i] {
        while (true) {
          std::unique_lock lock(m_mtx);
          m_addTaskCv.wait(
              lock, [this] { return !m_scheduledJobs.empty() || m_stop; });

          if (m_stop) {
            break;
          }

          auto job = m_scheduledJobs.pop().value();
          auto task = job._task;
          m_numberOfRunningTasks++;
          lock.unlock();

#ifdef BALTAZAR_DEBUGLOG
          std::cout << "[Thread" << i << "] "
                    << "Thread " << i << " has resources."
                    << "\n";

          std::cout << "[Thread" << i << "] "
                    << "Running a task = " << task->getIdentifier() << "\n";
#endif

#ifdef BALTAZAR_PROFILELOG
          job._startedTimePoint = std::chrono::steady_clock::now();
          job._threadId = static_cast<size_t>(i);
#endif

          task->run();

#ifdef BALTAZAR_PROFILELOG
          job._endedTimePoint = std::chrono::steady_clock::now();
#endif

          lock.lock();
          m_numberOfRunningTasks--;
          if (job._shouldSyncWhenDone) {
            bool success = m_doneJobs.push(job);
            assert(success && "Fatal error: mutex is locked twice.");
            lock.unlock();

            m_finishTaskCv.notify_all();

#ifdef BALTAZAR_DEBUGLOG
            std::cout << "[Thread" << i << "] "
                      << "Subbmiting task for sync = " << task->getIdentifier()
                      << "\n";
#endif
          } else {
            m_numberOfTasks--;
            lock.unlock();

            m_finishTaskCv.notify_all();
            m_popedTaskCv.notify_one();

#ifdef BALTAZAR_DEBUGLOG
            std::cout << "[Thread" << i << "] "
                      << "Discard task after finishing = "
                      << task->getIdentifier() << "\n";
#endif
          }
        }
      });
    }
  }

  ThreadPool(const ThreadPool &) = delete;
  ThreadPool(ThreadPool &&) noexcept = delete;

  /**
   * @brief Destroys the thread pool.
   *
   * Signals shutdown and waits for all worker threads to exit.
   */
  ~ThreadPool() {
    this->shutdown();

    for (auto &thread : m_threads) {
      if (thread.joinable()) {
        thread.join();
      }
    }
  }

  ThreadPool &operator=(const ThreadPool &) = delete;
  ThreadPool &operator=(ThreadPool &&other) noexcept = delete;

  /**
   * @brief Attempts to schedule a task without blocking.
   *
   * @param job Job to be scheduled.
   * @return true if the job was successfully scheduled;
   *         false if the queue is full.
   */
  bool tryScheduleTask(ThreadJob job) {
    std::unique_lock lock(m_mtx);

    if (m_numberOfTasks >= MAX_QUEUE_SIZE) {
      return false;
    }

#ifdef BALTAZAR_PROFILELOG
    job._scheduledTimePoint = std::chrono::steady_clock::now();
#endif

    if (!m_scheduledJobs.push(job)) {
      return false;
    }

    m_numberOfTasks++;

#ifdef BALTAZAR_DEBUGLOG
    std::cout << "Scheduling task " << job._task->getIdentifier() << "\n";
#endif

    lock.unlock();
    m_addTaskCv.notify_one();

    return true;
  }

  /**
   * @brief Schedules a task, blocking until space is available.
   *
   * @param job Job to be scheduled.
   * @return false if the pool is shutting down; true otherwise.
   */
  bool scheduleTask(ThreadJob job) {
    std::unique_lock lock(m_mtx);

    m_popedTaskCv.wait(lock, [this] {
      return ((m_numberOfTasks < MAX_QUEUE_SIZE) && !m_scheduledJobs.full()) ||
             m_stop;
    });

    if (m_stop) {
      return false;
    }

#ifdef BALTAZAR_PROFILELOG
    job._scheduledTimePoint = std::chrono::steady_clock::now();
#endif

    m_numberOfTasks++;
    bool success = m_scheduledJobs.push(job);
    assert(success && "Fatal error: mutex is locked twice.");

#ifdef BALTAZAR_DEBUGLOG
    std::cout << "Scheduling task " << job._task->getIdentifier() << "\n";
#endif

    lock.unlock();
    m_addTaskCv.notify_one();

    return true;
  }

  /**
   * @brief Attempts to retrieve a completed task without blocking.
   *
   * @return An Optional containing a completed job if available;
   *         otherwise, an empty Optional.
   */
  utils::Optional<ThreadJob> tryGetNextDoneTask() {
    std::unique_lock lock(m_mtx);

    if (m_doneJobs.empty()) {
      return utils::Optional<ThreadJob>();
    }

    m_numberOfTasks--;
    ThreadJob job = m_doneJobs.pop().value();
    assert(job._task != nullptr &&
           "Fatal error: Null pointer pushed to done tasks.");

#ifdef BALTAZAR_DEBUGLOG
    std::cout << "Reporting done task " << job._task->getIdentifier() << "\n";
#endif

    lock.unlock();
    m_popedTaskCv.notify_one();

    return job;
  }

  /**
   * @brief Retrieves the next completed task, blocking if necessary.
   *
   * @return An Optional containing the completed job, or an empty Optional
   *         if the pool is shutting down.
   */
  utils::Optional<ThreadJob> getNextDoneTask() {
    std::unique_lock lock(m_mtx);

    m_finishTaskCv.wait(lock, [this] { return !m_doneJobs.empty() || m_stop; });

    if (m_stop) {
      return utils::Optional<ThreadJob>();
    }

    m_numberOfTasks--;
    ThreadJob job = m_doneJobs.pop().value();
    assert(job._task != nullptr &&
           "Fatal error: Null pointer pushed to done tasks.");

#ifdef BALTAZAR_DEBUGLOG
    std::cout << "Reporting done task " << job._task->getIdentifier() << "\n";
#endif

    lock.unlock();
    m_popedTaskCv.notify_one();

    return job;
  }

  /**
   * @brief Blocks until all tasks have finished executing.
   *
   * @param stopFlag External flag that may be used to interrupt the wait.
   */
  void waitForAllTasks(std::atomic<bool> &stopFlag) {
    std::unique_lock lock(m_mtx);
    m_finishTaskCv.wait(lock, [this, &stopFlag] {
      m_stop = stopFlag;
      return (m_numberOfRunningTasks == 0 && m_scheduledJobs.empty()) || m_stop;
    });
  }

  /**
   * @brief Initiates shutdown of the thread pool.
   *
   * Wakes all worker threads and prevents new tasks from being scheduled.
   */
  void shutdown() {
    std::unique_lock lock(m_mtx);
    m_stop = true;

#ifdef BALTAZAR_DEBUGLOG
    std::cout << "Shutting down..."
              << "\n";
    std::cout << "Number of tasks = " << m_scheduledJobs.size() << "\n";
#endif

    lock.unlock();
    m_addTaskCv.notify_all();
  }
};
} // namespace baltazar::threadPool

#endif // BALTAZAR_THREAD_POOL_HPP
