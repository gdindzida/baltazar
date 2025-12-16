#ifndef BALTAZAR_TASK_QUEUE_HPP
#define BALTAZAR_TASK_QUEUE_HPP

#include "../utils/optional.hpp"
#include "thread_task.hpp"

#include <array>
#include <cstdio>
#include <cwchar>

namespace baltazar::threadPool {

/**
 * @brief Fixed-capacity FIFO queue for thread pool jobs.
 *
 * This class implements a circular buffer used to store and retrieve
 * @ref ThreadJob instances. The queue does not allocate memory dynamically
 * and has a compile-time maximum capacity.
 *
 * @tparam MAX_TASKS Maximum number of tasks the queue can hold.
 *
 * @note This class is not thread-safe. External synchronization is required
 *       if accessed concurrently from multiple threads.
 */
template <size_t MAX_TASKS> class TaskQueue {
  std::array<ThreadJob, MAX_TASKS> m_tasks{};
  size_t m_head = 0UL;
  size_t m_tail = 0UL;
  size_t m_size = 0UL;

public:
  TaskQueue() = default;

  /**
   * @brief Attempts to push a job into the queue.
   *
   * Adds the given job to the end of the queue if space is available.
   *
   * @param task The job to enqueue.
   * @return true if the job was successfully added, false if the queue is full.
   */
  [[nodiscard]] bool push(const ThreadJob task) {
    if (m_size >= MAX_TASKS) {
      return false;
    }

    m_tasks[m_tail] = task;
    m_tail = (m_tail + 1UL) % MAX_TASKS;
    m_size++;
    return true;
  }

  /**
   * @brief Removes and returns the next job from the queue.
   *
   * Retrieves the job at the front of the queue and removes it.
   *
   * @return An Optional containing the job if the queue is not empty;
   *         otherwise, an empty Optional.
   */
  const utils::Optional<ThreadJob> pop() { // NOLINT
    if (m_size <= 0UL) {
      return utils::Optional<ThreadJob>();
    }

    ThreadJob out = m_tasks[m_head];
    m_head = (m_head + 1UL) % MAX_TASKS;
    m_size--;
    return out;
  }

  /**
   * @brief Checks whether the queue is empty.
   *
   * @return true if the queue contains no jobs, false otherwise.
   */
  [[nodiscard]] bool empty() const { return m_size == 0UL; }

  /**
   * @brief Checks whether the queue is full.
   *
   * @return true if the queue has reached its maximum capacity, false
   * otherwise.
   */
  [[nodiscard]] bool full() const { return m_size == MAX_TASKS; }

  /**
   * @brief Returns the current number of queued jobs.
   *
   * @return Number of jobs currently stored in the queue.
   */
  [[nodiscard]] size_t size() const { return m_size; }
};
} // namespace baltazar::threadPool

#endif // BALTAZAR_TASK_QUEUE_HPP
