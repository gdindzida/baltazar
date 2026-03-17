#ifndef BALTAZAR_PROFILING_HPP
#define BALTAZAR_PROFILING_HPP

#include "../thread_pool/thread_task.hpp"
#include <cassert>
#include <chrono>
#include <cstddef>
#include <fstream>

#ifdef BALTAZAR_PROFILELOG
#include <iostream>
#endif

namespace baltazar::core {

/**
 * @brief Time unit used for profiling durations.
 */
using microsecs = std::chrono::microseconds;

/**
 * @brief Logs a completed thread job.
 *
 * Produces a single CSV-like line describing scheduling, execution,
 * and synchronization delays.
 *
 * Output format:
 * @code
 * J, <task_id>, <job_id>, <thread_id>,
 *    <scheduled_delay_us>, <execution_time_us>, <sync_wait_time_us>
 * @endcode
 *
 * @param ofs Output stream.
 * @param job Completed thread job.
 *
 * @note Only active when BALTAZAR_PROFILELOG is enabled.
 */
inline void logJobFunction(std::ofstream &ofs, threadPool::ThreadJob &job) {
#ifdef BALTAZAR_PROFILELOG
  auto scheduledTime = std::chrono::duration_cast<microsecs>(
      job._startedTimePoint - job._scheduledTimePoint);
  auto runningTime = std::chrono::duration_cast<microsecs>(
      job._endedTimePoint - job._startedTimePoint);
  auto waitingTime = std::chrono::duration_cast<microsecs>(
      job._syncedTimePoint - job._endedTimePoint);

  ofs << "J, " << job._task->getIdentifier() << ", " << job._id << ", "
      << job._threadId << ", " << scheduledTime.count() << ", "
      << runningTime.count() << ", " << waitingTime.count() << "\n";
#endif
}

/**
 * @brief Logs the duration of a completed execution wave.
 *
 * Output format:
 * @code
 * W, <wave_number>, <duration_us>
 * @endcode
 *
 * @param ofs Output stream.
 * @param waveNumber Wave index.
 * @param duration Wave execution duration.
 */
inline void logWaveFunction(std::ofstream &ofs, size_t waveNumber,
                            microsecs duration) {
  ofs << "W, " << waveNumber << ", " << duration.count() << "\n";
}

/**
 * @brief Logs the total runtime of a full execution.
 *
 * Output format:
 * @code
 * R, <duration_us>
 * @endcode
 *
 * @param ofs Output stream.
 * @param duration Total runtime.
 */
inline void logRunFunction(std::ofstream &ofs, microsecs duration) {
  ofs << "R, " << duration.count() << "\n";
}

/**
 * @brief Logs a custom duration measurement.
 *
 * Output format:
 * @code
 * C, <identifier>, <duration_us>
 * @endcode
 *
 * @param ofs Output stream.
 * @param identifer User-defined identifier.
 * @param duration Measured duration.
 */
inline void logCustomDurationFunction(std::ofstream &ofs, size_t identifer,
                                      microsecs duration) {
  ofs << "C, " << identifer << ", " << duration.count() << "\n";
}

/**
 * @brief Abstract interface for core profilers.
 *
 * Defines a unified API for logging execution metrics such as jobs,
 * waves, runs, and custom timing events.
 *
 * Implementations may be single-threaded, multi-threaded, or no-op.
 */
// NOLINTNEXTLINE
class ICoreProfiler {
public:
  virtual ~ICoreProfiler() = default;

  /** Logs a completed thread job. */
  virtual void logJob(threadPool::ThreadJob &job) = 0;
  /** Logs a completed execution wave. */
  virtual void logWave(microsecs waveTime, size_t waveNumber) = 0;
  /** Logs total execution runtime. */
  virtual void logRun(microsecs runTime) = 0;
  /** Logs a custom timing difference. */
  virtual void logCustomDiff(microsecs totalTime, size_t customIdentifier) = 0;
  /** Enables profiling output. */
  virtual void turnOn() = 0;
  /** Disables profiling output. */
  virtual void turnOff() = 0;
};

/**
 * @brief Synchronous, single-threaded profiler implementation.
 *
 * Profiling data is written directly to the output stream
 * from the calling thread.
 *
 * @tparam QUEUE_SIZE Number of jobs written before flushing the stream.
 *
 * @note Suitable for serial execution or debugging.
 */
template <size_t QUEUE_SIZE>
class SingleThreadedCoreProfiler : public ICoreProfiler {
public:
  /**
   * @brief Constructs a single-threaded profiler.
   *
   * @param stream Output stream for profiling data.
   * @param isOn Enables or disables profiling.
   */
  SingleThreadedCoreProfiler(std::ofstream *stream, bool isOn) {
    assert(stream != nullptr && "Given stream is null.");
    m_out = stream;
    m_on = isOn;
  }

  SingleThreadedCoreProfiler(const SingleThreadedCoreProfiler &other) = default;
  SingleThreadedCoreProfiler(SingleThreadedCoreProfiler &&other) = default;
  ~SingleThreadedCoreProfiler() {}

  SingleThreadedCoreProfiler &
  operator=(const SingleThreadedCoreProfiler &) = default;
  SingleThreadedCoreProfiler &
  operator=(SingleThreadedCoreProfiler &&other) noexcept = default;

  /**
   * @brief Logs the duration of a completed execution wave.
   *
   * Delegates logging to the shared wave logging helper.
   *
   * @param waveTime Duration of the wave.
   * @param waveNumber Index of the executed wave.
   *
   * @see logWaveFunction
   * @see ICoreProfiler::logWave
   */
  void logJob(threadPool::ThreadJob &job) override {
    if (!m_on) {
      return;
    }

    logJobFunction(*m_out, job);

    m_counter++;
    if (m_counter >= QUEUE_SIZE) {
      m_counter = 0;
      m_out->flush();
    }
  }

  /**
   * @brief Logs the duration of a completed execution wave.
   *
   * Delegates logging to the shared wave logging helper.
   *
   * @param waveTime Duration of the wave.
   * @param waveNumber Index of the executed wave.
   *
   * @see logWaveFunction
   * @see ICoreProfiler::logWave
   */
  void logWave(microsecs waveTime, size_t waveNumber) override {
    logWaveFunction(*m_out, waveNumber, waveTime);
  }

  /**
   * @brief Logs the total runtime of an execution run.
   *
   * Writes a single run record to the output stream.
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
   * Used for user-defined or subsystem-specific duration tracking.
   *
   * @param totalTime Measured duration.
   * @param customIdentifier User-defined identifier.
   *
   * @see logCustomDurationFunction
   * @see ICoreProfiler::logCustomDiff
   */
  void logCustomDiff(microsecs totalTime, size_t customIdentifier) override {
    logCustomDurationFunction(*m_out, customIdentifier, totalTime);
  }

  /**
   * @brief Enables profiling output.
   *
   * After calling this method, profiling events will be written
   * to the output stream.
   *
   * @see turnOff
   * @see ICoreProfiler::turnOn
   */
  void turnOn() override { m_on = true; }

  /**
   * @brief Disables profiling output.
   *
   * Profiling events will be ignored until profiling is enabled again.
   *
   * @see turnOn
   * @see ICoreProfiler::turnOff
   */
  void turnOff() override { m_on = false; }

private:
  std::ofstream *m_out;
  size_t m_counter{0};
  bool m_on;
};

/**
 * @brief No-op profiler implementation.
 *
 * Discards all profiling calls with zero runtime overhead.
 * Useful when profiling is disabled.
 */
class NullProfiler : public ICoreProfiler {
public:
  NullProfiler(std::ofstream *stream, bool isOn) {}
  NullProfiler(const NullProfiler &other) = default;
  NullProfiler(NullProfiler &&other) = default;
  ~NullProfiler() {}

  NullProfiler &operator=(const NullProfiler &) = default;
  NullProfiler &operator=(NullProfiler &&other) noexcept = default;

  void logJob(threadPool::ThreadJob &job) override {}

  void logWave(microsecs waveTime, size_t waveNumber) override {}

  void logRun(microsecs runTime) override {}

  void logCustomDiff(microsecs totalTime, size_t customIdentifier) override {}

  void turnOn() override {}

  void turnOff() override {}

private:
};

} // namespace baltazar::core

#endif // BALTAZAR_PROFILING_HPP
