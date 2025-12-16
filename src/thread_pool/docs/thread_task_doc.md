# Thread Task Interface Documentation

## Table of contents

- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [IThreadTask Interface](#ithreadtask-interface)
    - [Description](#description-1)
    - [Class Definition](#class-definition)
    - [Methods](#methods)
    - [Custom Task Example](#custom-task-example)
- [ThreadJob wrapper](#threadjob-wrapper)
    - [Profiling Support (Optional)](#profiling-support-optional)
- [NullThreadTask](#nullthreadtask)
    - [Description](#description-2)
    - [Class Definition](#class-definition-1)
    - [Global Instance](#global-instance)
    - [Example usage](#example-usage)
- [Design Notes](#design-notes)
- [Thread Safety Considerations](#thread-safety-considerations)
- [Summary](#summary)

---

## File
`thread_task.hpp`

## Namespace
`baltazar::threadPool`


## Overview

`thread_task.hpp` defines the core **task abstraction** used by the Baltazar thread pool system. It provides an interface for executable tasks, optional profiling support, and a built-in null-object implementation.
This design allows work units to be scheduled, executed, and optionally measured by worker threads in a thread pool.

## IThreadTask Interface

### Description

`IThreadTask` represents a unit of work that can be executed by a thread pool worker.

All tasks submitted to the thread pool must implement this interface.

### Class Definition

```cpp
class IThreadTask {
public:
    virtual ~IThreadTask() = default;
    virtual void execute() = 0;
};
```


### Methods

#### `execute()`

```cpp
virtual void execute() = 0;
```

- **Description:** Executes the task logic.
- **Threading:** Called by a worker thread.
- **Notes:** Must be thread-safe if shared state is accessed.

### Custom Task Example

```cpp
class PrintTask : public baltazar::threadPool::IThreadTask {
public:
    void execute() override {
        std::cout << "Hello from thread pool!" << std::endl;
    }
};
```

## ThreadJob wrapper

This wrapper contains all information needed for task scheduling and execution. It also contains profiling info described in next section.

### Profiling Support (Optional)

When `PROFILELOG` is defined, tasks can track execution duration.

```cpp
#ifdef PROFILELOG
  std::chrono::steady_clock::time_point _scheduledTimePoint;
  std::chrono::steady_clock::time_point _startedTimePoint;
  std::chrono::steady_clock::time_point _endedTimePoint;
  std::chrono::steady_clock::time_point _syncedTimePoint;
  size_t _threadId;
#endif
```

- Stores the times taken to schedule, execute and sync the task
- Useful for performance analysis and logging


## NullThreadTask

### Description

`NullThreadTask` is a concrete implementation of `IThreadTask` that performs **no work**.

It follows the **Null Object Pattern**, allowing safe use where a task is required but no action is needed.

### Class Definition

```cpp
class NullThreadTask final : public IThreadTask {
public:
    void execute() override {}
};
```

### Global Instance

```cpp
const NullThreadTask nullThreadTask{};
```

A globally available instance of `NullThreadTask`.

### Example Usage

```cpp
using namespace baltazar::threadPool;

IThreadTask& task = nullThreadTask;
task.execute(); // Safe no-op
```



## Design Notes

- Interface-based design for flexibility
- No ownership assumptions on task lifetime
- Minimal runtime overhead
- Header-only abstraction


## Thread Safety Considerations

- `execute()` may run concurrently
- Protect shared mutable state
- Prefer immutable or thread-local data


## Summary

`thread_task.hpp` provides a clean and extensible foundation for representing executable work in a thread pool, with optional profiling and safe defaults via a null task implementation.