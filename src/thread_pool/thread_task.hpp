#ifndef BALTAZAR_THREAD_TASK_HPP
#define BALTAZAR_THREAD_TASK_HPP

#include <cstddef>

#ifdef PROFILELOG
#include <chrono>
#endif

namespace baltazar::threadPool {

// NOLINTNEXTLINE
class IThreadTask {
public:
  virtual ~IThreadTask() = default;

  virtual void run() const = 0;
  [[nodiscard]] virtual size_t getIdentifier() const = 0;
};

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

  void run() const override {}
  [[nodiscard]] size_t getIdentifier() const override { return 0UL; }
};

struct ThreadJob {
  IThreadTask *_task;
  size_t _id;
  bool _shouldSyncWhenDone;
#ifdef PROFILELOG
  std::chrono::steady_clock::time_point _scheduledTimePoint;
  std::chrono::steady_clock::time_point _startedTimePoint;
  std::chrono::steady_clock::time_point _endedTimePoint;
  std::chrono::steady_clock::time_point _syncedTimePoint;
  size_t _threadId;
#endif
};

const NullThreadTask nullThreadTask{};

} // namespace baltazar::threadPool

#endif // BALTAZAR_THREAD_TASK_HPP
