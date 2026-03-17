#ifndef BALTAZAR_THREAD_TASK_HPP
#define BALTAZAR_THREAD_TASK_HPP

#include <cstddef>

#ifdef BALTAZAR_PROFILELOG
#include <chrono>
#endif

namespace baltazar::threadPool {

/**
 * @brief Interface representing a task executable by a thread pool.
 *
 * Implementations of this interface encapsulate a unit of work that can be
 * scheduled and executed by a worker thread.
 *
 */
// NOLINTNEXTLINE
class IThreadTask {
public:
  virtual ~IThreadTask() = default;

  /**
   * @brief Executes the task.
   *
   * This method is called by a worker thread when the task is scheduled to run.
   * TODO: The method must not throw exceptions.
   */
  virtual void run() const = 0;

  /**
   * @brief Returns a identifier for this task.
   *
   * @return A task identifier, used for tracking or debugging purposes.
   */
  [[nodiscard]] virtual size_t getIdentifier() const = 0;
};

/**
 * @brief No-op implementation of IThreadTask.
 *
 * This task performs no work when executed and always returns an identifier of
 * 0. It is typically used as a sentinel or placeholder task.
 */
class NullThreadTask final : public IThreadTask {
public:
  // NOLINTNEXTLINE
  NullThreadTask() {}
  NullThreadTask(const NullThreadTask &) = default;
  NullThreadTask(NullThreadTask &&) noexcept = default;
  // NOLINTNEXTLINE
  ~NullThreadTask() override {}

  NullThreadTask &operator=(const NullThreadTask &) = default;
  NullThreadTask &operator=(NullThreadTask &&other) noexcept = default;

  /**
   * @brief Executes the task.
   *
   * This implementation performs no operation.
   */
  void run() const override {}

  /**
   * @brief Returns the task identifier.
   *
   * @return Always returns 0.
   */
  [[nodiscard]] size_t getIdentifier() const override { return 0UL; }
};

/**
 * @brief Represents a scheduled job within the thread pool.
 *
 * This structure binds a task to its execution metadata, including
 * synchronization requirements and optional profiling timestamps.
 *
 * @warning The task pointer is non-owning; the caller is responsible for
 * managing the lifetime of the referenced task.
 */
struct ThreadJob {
  IThreadTask *_task;
  size_t _id;
  bool _shouldSyncWhenDone;
#ifdef BALTAZAR_PROFILELOG
  std::chrono::steady_clock::time_point _scheduledTimePoint;
  std::chrono::steady_clock::time_point _startedTimePoint;
  std::chrono::steady_clock::time_point _endedTimePoint;
  std::chrono::steady_clock::time_point _syncedTimePoint;
  size_t _threadId;
#endif
};

/**
 * @brief Global instance of a null task.
 *
 * This object can be used wherever a valid IThreadTask reference is required
 * but no actual work should be performed.
 */
const NullThreadTask nullThreadTask{};

} // namespace baltazar::threadPool

#endif // BALTAZAR_THREAD_TASK_HPP
