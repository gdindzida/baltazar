#ifndef BALTAZAR_MULTITHREADED_PROFILING_HPP
#define BALTAZAR_MULTITHREADED_PROFILING_HPP
#include "../thread_pool/thread_task.hpp"
#include "../thread_pool/thread_task_queue.hpp"
#include "profiling.hpp"
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <fstream>
#include <mutex>
#include <thread>

namespace baltazar::core {

/**
 * @brief Asynchronous, multi-threaded profiler for core execution.
 *
 * MultiThreadedCoreProfiler decouples profiling I/O from execution threads
 * by pushing profiling jobs into a lock-protected queue that is consumed
 * by a dedicated logging thread.
 *
 * This design prevents worker threads from blocking on file I/O.
 *
 * @tparam QUEUE_SIZE Maximum number of profiling jobs buffered before
 *         producers block.
 */
template <size_t QUEUE_SIZE>
class MultiThreadedCoreProfiler : public ICoreProfiler {
public:
  /**
   * @brief Constructs a multi-threaded profiler.
   *
   * Spawns a background logging thread that continuously drains
   * profiling jobs from an internal queue.
   *
   * @param stream Output stream used for logging.
   * @param isOn Enables or disables profiling.
   *
   * @note @p stream must not be null.
   */
  // NOLINTNEXTLINE
  MultiThreadedCoreProfiler(std::ofstream *stream, bool isOn) {
    assert(stream != nullptr && "Given stream is null.");
    m_out = stream;
    m_loggingThread =
        std::thread(&MultiThreadedCoreProfiler<QUEUE_SIZE>::processQueue, this);
    m_on = isOn;
  }

  MultiThreadedCoreProfiler(const MultiThreadedCoreProfiler &other) = delete;
  MultiThreadedCoreProfiler(MultiThreadedCoreProfiler &&other) = default;

  /**
   * @brief Destructor.
   *
   * Signals the logging thread to stop and joins it before destruction.
   */
  ~MultiThreadedCoreProfiler() {
    this->shutdown();

    if (m_loggingThread.joinable()) {
      m_loggingThread.join();
    }
  }

  MultiThreadedCoreProfiler &
  operator=(const MultiThreadedCoreProfiler &) = default;
  MultiThreadedCoreProfiler &
  operator=(MultiThreadedCoreProfiler &&other) noexcept = default;

  /**
   * @brief Stops the logging thread and unblocks waiting producers.
   */
  void shutdown() {
    std::unique_lock lock(m_mtx);
    m_stop = true;

    lock.unlock();
    m_addTaskCv.notify_all();
  }

  /**
   * @brief Logs a completed job asynchronously.
   *
   * Pushes the job into an internal queue to be processed by the
   * dedicated logging thread.
   *
   * This call may block if the internal queue is full.
   *
   * @param job Completed thread job.
   *
   * @see processQueue
   * @see logJobFunction
   * @see ICoreProfiler::logJob
   */
  void logJob(threadPool::ThreadJob &job) override {
    std::unique_lock lock(m_mtx);

    m_popedTaskCv.wait(lock, [this] { return !m_tasksToLog.full() || m_stop; });

    if (m_stop) {
      return;
    }

    bool success = m_tasksToLog.push(job);
    assert(success && "Fatal error: mutex is locked twice.");

    lock.unlock();
    m_addTaskCv.notify_one();
  }

  /**
   * @brief Logs the duration of a completed execution wave.
   *
   * This operation is synchronous and writes directly to the output
   * stream under mutex protection.
   *
   * @param waveTime Duration of the wave.
   * @param waveNumber Index of the wave.
   *
   * @see logWaveFunction
   * @see ICoreProfiler::logWave
   */
  void logWave(microsecs waveTime, size_t waveNumber) override {
    std::lock_guard lockGuard{m_mtx};
    logWaveFunction(*m_out, waveNumber, waveTime);
  }

  /**
   * @brief Logs the total runtime of a full execution run.
   *
   * @param runTime Total execution duration.
   *
   * @see logRunFunction
   * @see ICoreProfiler::logRun
   */
  void logRun(microsecs runTime) override { logRunFunction(*m_out, runTime); }

  /**
   * @brief Logs a custom timing measurement.
   *
   * Useful for profiling user-defined execution phases or subsystems.
   *
   * @param totalTime Measured duration.
   * @param customIdentifier User-defined identifier.
   *
   * @see logCustomDurationFunction
   * @see ICoreProfiler::logCustomDiff
   */
  void logCustomDiff(microsecs totalTime, size_t customIdentifier) override {
    std::lock_guard lockGuard{m_mtx};
    logCustomDurationFunction(*m_out, customIdentifier, totalTime);
  }

  /**
   * @brief Enables profiling output.
   *
   * After calling this method, logging operations will be accepted
   * and written to the output stream.
   *
   * @see turnOff
   * @see ICoreProfiler::turnOn
   */
  void turnOn() override { m_on = true; }

  /**
   * @brief Disables profiling output.
   *
   * Logging requests will be ignored until profiling is enabled again.
   *
   * @see turnOn
   * @see ICoreProfiler::turnOff
   */
  void turnOff() override { m_on = false; }

private:
  /**
   * @brief Background thread function that processes queued profiling jobs.
   *
   * Continuously waits for jobs to appear in the queue, writes them to
   * the output stream, and flushes the stream periodically.
   */
  void processQueue() {
    while (!m_stop) {
      std::unique_lock<std::mutex> lock(m_mtx);
      m_addTaskCv.wait(lock, [&] { return m_stop || !m_tasksToLog.empty(); });

      while (!m_tasksToLog.empty()) {
        utils::Optional<threadPool::ThreadJob> job = m_tasksToLog.pop();
        if (job.has_value()) {
          logJobFunction(*m_out, job.value());
        }
      }
      m_out->flush();
      lock.unlock();
      m_popedTaskCv.notify_all();
    }
  }

  std::ofstream *m_out;
  std::thread m_loggingThread;
  threadPool::TaskQueue<QUEUE_SIZE> m_tasksToLog;
  std::mutex m_mtx;
  std::condition_variable m_addTaskCv;
  std::condition_variable m_popedTaskCv;
  bool m_stop{false};
  std::atomic<bool> m_on;
};

} // namespace baltazar::core

#endif // BALTAZAR_MULTITHREADED_PROFILING_HPP
