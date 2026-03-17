# Thread Task Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [IThreadTask](#ithreadtask)
  - [Public Interface](#public-interface)
- [NullThreadTask](#nullthreadtask)
  - [Public Interface](#public-interface-1)
- [ThreadJob](#threadjob)
- [Global Instances](#global-instances)
- [Summary](#summary)

---

## File

`thread_task.hpp`

## Namespace

`baltazar::threadPool`

## Overview

`thread_task.hpp` defines the core abstractions for representing executable tasks within the Baltazar concurrency framework. It provides an interface for tasks that can be scheduled and executed by the thread pool, along with supporting structures for job metadata and profiling.

---

## IThreadTask

### Description

Abstract interface representing a task that can be executed by a thread pool. Implementations of this interface encapsulate a unit of work that can be scheduled and executed by a worker thread.

### Public Interface

#### Destructor

```cpp
virtual ~IThreadTask() = default;
```

#### `run`

```cpp
virtual void run() const = 0;
```

- Executes the task.
- This method is called by a worker thread when the task is scheduled to run.

#### `getIdentifier`

```cpp
[[nodiscard]] virtual size_t getIdentifier() const = 0;
```

- Returns a unique identifier for this task.
- Used for tracking or debugging purposes.

---

## NullThreadTask

### Description

A no-op implementation of `IThreadTask`. This task performs no work when executed and always returns an identifier of 0. It is typically used as a sentinel or placeholder task.

### Public Interface

#### Constructor

```cpp
NullThreadTask();
```

#### `run`

```cpp
void run() const override;
```

- This implementation performs no operation.

#### `getIdentifier`

```cpp
[[nodiscard]] size_t getIdentifier() const override;
```

- Always returns `0`.

---

## ThreadJob

### Description

Represents a scheduled job within the thread pool. This structure binds a task to its execution metadata, including synchronization requirements and optional profiling timestamps.

### Members

```cpp
struct ThreadJob {
  IThreadTask *_task;           // Pointer to the task
  size_t _id;                   // Job identifier
  bool _shouldSyncWhenDone;     // Whether to sync after completion
  
#ifdef BALTAZAR_PROFILELOG
  std::chrono::steady_clock::time_point _scheduledTimePoint;
  std::chrono::steady_clock::time_point _startedTimePoint;
  std::chrono::steady_clock::time_point _endedTimePoint;
  std::chrono::steady_clock::time_point _syncedTimePoint;
  size_t _threadId;
#endif
};
```

- **_task**: Pointer to the task to execute (non-owning)
- **_id**: Unique identifier for this job
- **_shouldSyncWhenDone**: Flag indicating whether the job should be returned via the done queue after completion

### Profiling Members

When `BALTAZAR_PROFILELOG` is defined:
- **_scheduledTimePoint**: When the task was scheduled
- **_startedTimePoint**: When task execution began
- **_endedTimePoint**: When task execution completed
- **_syncedTimePoint**: When task was synchronized
- **_threadId**: ID of the thread that executed the task

---

## Global Instances

### `nullThreadTask`

```cpp
const NullThreadTask nullThreadTask{};
```

Global instance of a null task. This object can be used wherever a valid `IThreadTask` reference is required but no actual work should be performed.

---

## Summary

The `thread_task.hpp` file provides the foundational task abstraction for the Baltazar framework:
- `IThreadTask` defines the interface for executable tasks
- `NullThreadTask` provides a no-op implementation for placeholder tasks
- `ThreadJob` bundles task execution with metadata for scheduling and profiling
