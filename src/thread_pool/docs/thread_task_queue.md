# Thread Task Queue Documentation

## Contents
- [Overview](#overview)
- [File](#file)
- [Namespace](#namespace)
- [ThreadTaskQueue](#threadtaskqueue)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface)
  - [Queue State Queries](#queue-state-queries)
- [Design Notes](#design-notes)
- [Thread Safety](#thread-safety)
- [Summary](#summary)

---

## File

`thread_task_queue.hpp`

## Namespace

`baltazar::threadPool`

## Overview
`thread_task_queue.hpp` defines a **fixed-capacity FIFO task queue** used by the Baltazar thread pool.  
It is implemented as a circular buffer optimized for predictable performance and zero dynamic allocation.

The queue stores pointers to `IThreadTask` objects and supports fast push/pop operations.

## ThreadTaskQueue

### Description

`ThreadTaskQueue` is a template-based circular queue with a compile-time fixed capacity.  
It is designed for use inside a thread pool where deterministic memory usage is required.


### Template Parameters

```cpp
template <size_t MAX_TASKS>
class ThreadTaskQueue;
```

- **MAX_TASKS** – Maximum number of tasks the queue can hold


### Stored Type

```cpp
IThreadTask*
```

Tasks are stored as raw pointers.  
Ownership and lifetime management are handled externally.


### Public Interface

#### `push`

```cpp
bool push(IThreadTask* task);
```

- Adds a task to the queue
- Returns `false` if the queue is full


#### `pop`

```cpp
optional<IThreadTask*> pop();
```

- Removes and returns the optional containing next task
- Returns an empty optional if the queue is empty


### Queue State Queries

#### `empty`

```cpp
bool empty() const;
```

Returns `true` if no tasks are stored.


#### `full`

```cpp
bool full() const;
```

Returns `true` if the queue has reached capacity.


#### `size`

```cpp
size_t size() const;
```

Returns the current number of queued tasks.


## Design Notes

- Fixed-size circular buffer
- No dynamic memory allocation
- Cache-friendly contiguous storage
- Deterministic performance characteristics


## Thread Safety

- This class is **not thread-safe**
- Synchronization must be handled externally
- Typically protected by a mutex or used in a single-producer/single-consumer context


## Summary

`ThreadTaskQueue` provides a fast, predictable, fixed-capacity task queue suitable for high-performance thread pool implementations where memory allocation must be avoided.