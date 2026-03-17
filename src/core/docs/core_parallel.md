# Parallel Core Runner Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [ParallelCoreRunner](#parallelcorerunner)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface)
    - [Constructor](#constructor)
    - [Execution Methods](#execution-methods)
  - [Profiler Integration](#profiler-integration)
- [Design Notes](#design-notes)
- [Summary](#summary)

---

## File

`core_parallel.hpp`

## Namespace

`baltazar::core`

## Overview

`core_parallel.hpp` defines the parallel execution engine for DAG-based workloads. This class coordinates the execution of a `dag::NodeList` using a `threadPool::ThreadPool`. Nodes are scheduled once their dependencies are satisfied and may be executed repeatedly in waves, loops, or single passes.

Optional profiling support allows fine-grained timing of task execution and synchronization.

---

## ParallelCoreRunner

### Description

Parallel execution engine for DAG-based workloads. Coordinates execution of a `dag::NodeList` using a `threadPool::ThreadPool`. Nodes are scheduled once their dependencies are satisfied and may be executed repeatedly in waves or loops.

### Template Parameters

```cpp
template <typename ProfilerType = NullProfiler>
class ParallelCoreRunner;
```

- **ProfilerType** – Profiler implementation type. Defaults to `NullProfiler`.

### Constructor

```cpp
ParallelCoreRunner(std::ofstream *stream = nullptr, bool profilerOn = false);
```

- Constructs a ParallelCoreRunner.
- **Parameters:**
  - `stream` – Output stream used by the profiler.
  - `profilerOn` – Enables or disables profiling.
- **Note:** If ProfilerType is not `NullProfiler`, `stream` must not be null.

### Execution Methods

#### `runNodeListParallelOnce`

```cpp
template <size_t NUM_OF_NODES, size_t NUMBER_OF_THREADS, size_t TASK_BUFFER_SIZE>
void runNodeListParallelOnce(
    dag::NodeList<NUM_OF_NODES> &nodes,
    threadPool::ThreadPool<NUMBER_OF_THREADS, TASK_BUFFER_SIZE> &tPool,
    std::atomic<bool> &stopFlag, ICoreProfiler *profiler = nullptr);
```

- Executes a node list once in parallel.
- Nodes are scheduled when all their dependencies have completed.
- Execution continues until all nodes have completed or the stop flag is raised.
- **Template Parameters:**
  - `NUM_OF_NODES` – Number of nodes in the DAG.
  - `NUMBER_OF_THREADS` – Number of worker threads in the thread pool.
  - `TASK_BUFFER_SIZE` – Thread pool task buffer capacity.
- **Parameters:**
  - `nodes` – DAG node list to execute.
  - `tPool` – Thread pool used for execution.
  - `stopFlag` – External flag used to interrupt execution.
  - `profiler` – Optional profiler override (currently unused).

#### `runNodeListParallelNTimes`

```cpp
template <size_t NUM_OF_NODES, size_t NUMBER_OF_THREADS, size_t TASK_BUFFER_SIZE>
void runNodeListParallelNTimes(
    dag::NodeList<NUM_OF_NODES> &nodes,
    threadPool::ThreadPool<NUMBER_OF_THREADS, TASK_BUFFER_SIZE> &tPool,
    std::atomic<bool> &stopFlag, size_t n, ICoreProfiler *profiler = nullptr);
```

- Executes a node list multiple times.
- Each iteration represents a single execution wave of the DAG.
- **Parameters:**
  - `nodes` – DAG node list.
  - `tPool` – Thread pool used for execution.
  - `stopFlag` – External stop flag.
  - `n` – Number of iterations.
  - `profiler` – Optional profiler override (currently unused).

#### `runNodeListParallelLoop`

```cpp
template <size_t NUM_OF_NODES, size_t NUMBER_OF_THREADS, size_t TASK_BUFFER_SIZE>
void runNodeListParallelLoop(
    dag::NodeList<NUM_OF_NODES> &nodes,
    threadPool::ThreadPool<NUMBER_OF_THREADS, TASK_BUFFER_SIZE> &tPool,
    std::atomic<bool> &stopFlag, ICoreProfiler *profiler = nullptr);
```

- Continuously executes a node list until stopped.
- This function repeatedly executes the DAG in waves until the stop flag becomes true.
- **Parameters:**
  - `nodes` – DAG node list.
  - `tPool` – Thread pool used for execution.
  - `stopFlag` – External stop flag.
  - `profiler` – Optional profiler override (currently unused).

### Profiler Integration

When `BALTAZAR_PROFILELOG` is enabled, the runner automatically logs:
- Job execution times (scheduling delay, execution time, sync wait time)
- Wave durations (time for each complete DAG traversal)
- Total run time (cumulative time for all waves)

---

## Design Notes

- Uses dependency tracking to ensure nodes execute only when ready
- Supports external stop flag for graceful interruption
- Profiler integration is conditional on `BALTAZAR_PROFILELOG` compile-time flag
- Thread pool and DAG are managed externally

---

## Summary

`ParallelCoreRunner` provides parallel execution of DAG-based workloads with:
- Automatic dependency-based scheduling
- Support for single, multiple, and infinite execution modes
- Optional profiling for performance analysis
- Clean integration with Baltazar's thread pool abstraction
