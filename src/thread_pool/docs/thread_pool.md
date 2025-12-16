# Thread Pool Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [ThreadPool](#threadpool)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface)
    - [Job Scheduling](#job-scheduling)
    - [Job Synchronization](#job-synchronization)
  - [Worker Threads](#worker-threads)
  - [Shutdown Behavior](#shutdown-behavior)
- [Design Notes](#design-notes)
- [Thread Safety](#thread-safety)
- [Summary](#summary)

---


## File

`thread_pool.hpp`

## Namespace

`baltazar::threadPool`

## Overview

`thread_pool.hpp` defines the core **thread pool implementation** for the Baltazar concurrency framework. It manages a set of worker threads that execute `IThreadTask` instances pulled from a fixed-capacity task queue. The thread pool provides deterministic behavior, controlled shutdown, and minimal runtime overhead.


## ThreadPool

### Description

`ThreadPool` is a template-based thread pool that:
- Spawns a fixed number of worker threads
- Pulls tasks from a `ThreadTaskQueue`
- Executes tasks via the `IThreadTask` interface

It is designed for predictable performance and explicit lifetime control.


### Template Parameters

```cpp
template <size_t NUM_THREADS, size_t MAX_TASKS>
class ThreadPool;
```

- **NUM_THREADS** – Number of worker threads
- **MAX_TASKS** – Maximum number of queued tasks


### Public Interface

#### Constructor

```cpp
ThreadPool();
```

- Initializes worker threads
- Starts task execution loop


#### Destructor

```cpp
~ThreadPool();
```

- Signals shutdown
- Waits for worker threads to exit
- Flushes remaining tasks


#### Job Scheduling

##### `scheduleTask`

```cpp
bool scheduleTask(ThreadJob task);
```

- Adds a task to the queue
- Blocks or fails if the queue is full (implementation-defined)
- Returns `true` on success

##### `tryScheduleTask`

```cpp
bool tryScheduleTask(ThreadJob task);
```

- Adds a task to the queue
- Blocks or fails if the queue is full (implementation-defined)
- Returns `true` on success

#### Job Synchronization

##### `getNextDoneTask`

```cpp
utils::Optional<ThreadJob> getNextDoneTask();
```

- Retrieves the next completed task, blocking if necessary.
- Returns an Optional containing the completed job, or an empty Optional if the pool is shutting down.

##### `tryGetNextDoneTask`

```cpp
utils::Optional<ThreadJob> tryGetNextDoneTask();
```
- Attempts to retrieve a completed task without blocking.
- Returns an Optional containing a completed job if available otherwise, an empty Optional.

##### `waitForAllTasks`

```cpp
void waitForAllTasks(std::atomic<bool> &stopFlag);
```
- Blocks until all tasks have finished executing.
- stopFlag is an external flag that may be used to interrupt the wait.

### Worker Threads

Each worker thread:
1. Waits on a condition variable
2. Pops a task from the queue
3. Executes `task->execute()`
4. Repeats until shutdown is signaled

### Shutdown Behavior

- Shutdown is triggered in the destructor
- All waiting threads are notified
- No new tasks are accepted after shutdown begins
- Threads are joined before destruction completes

## Design Notes

- Fixed-size thread pool
- Fixed-capacity task queue
- No dynamic memory allocation for tasks
- Clear ownership boundaries (tasks managed externally)


## Thread Safety

- `schedule()` is thread-safe
- Worker threads synchronize internally
- Task implementations must be thread-safe themselves


## Summary

`ThreadPool` provides a robust, deterministic thread pool abstraction built on top of `IThreadTask` and `ThreadTaskQueue`, suitable for high-performance and low-latency systems.