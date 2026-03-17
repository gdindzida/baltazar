# Thread Task Queue Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [TaskQueue](#taskqueue)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface)
- [Summary](#summary)

---

## File

`thread_task_queue.hpp`

## Namespace

`baltazar::threadPool`

## Overview

`thread_task_queue.hpp` defines a fixed-capacity FIFO queue for thread pool jobs. This class implements a circular buffer used to store and retrieve `ThreadJob` instances. The queue does not allocate memory dynamically and has a compile-time maximum capacity.

---

## TaskQueue

### Description

A fixed-capacity FIFO queue for thread pool jobs. This class implements a circular buffer used to store and retrieve `ThreadJob` instances. The queue does not allocate memory dynamically and has a compile-time maximum capacity.

### Template Parameters

```cpp
template <size_t MAX_TASKS>
class TaskQueue;
```

- **MAX_TASKS** – Maximum number of tasks the queue can hold.

### Public Interface

#### Constructor

```cpp
TaskQueue() = default;
```

- Default constructs the queue with empty state.

#### `push`

```cpp
[[nodiscard]] bool push(const ThreadJob task);
```

- Attempts to push a job into the queue.
- Adds the given job to the end of the queue if space is available.
- **Parameters:**
  - `task` – The job to enqueue.
- **Returns:** `true` if the job was successfully added, `false` if the queue is full.

#### `pop`

```cpp
const utils::Optional<ThreadJob> pop();
```

- Removes and returns the next job from the queue.
- Retrieves the job at the front of the queue and removes it.
- **Returns:** An `Optional` containing the job if the queue is not empty; otherwise, an empty `Optional`.

#### `empty`

```cpp
[[nodiscard]] bool empty() const;
```

- Checks whether the queue is empty.
- **Returns:** `true` if the queue contains no jobs, `false` otherwise.

#### `full`

```cpp
[[nodiscard]] bool full() const;
```

- Checks whether the queue is full.
- **Returns:** `true` if the queue has reached its maximum capacity, `false` otherwise.

#### `size`

```cpp
[[nodiscard]] size_t size() const;
```

- Returns the current number of queued jobs.
- **Returns:** Number of jobs currently stored in the queue.

---

## Summary

`TaskQueue` provides a lock-free, fixed-capacity queue suitable for high-performance concurrent systems:
- No dynamic memory allocation
- Compile-time capacity via template parameter
- Thread-unsafe (requires external synchronization when accessed from multiple threads)
