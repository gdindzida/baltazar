# Serial Core Runner Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [SerialCoreRunner](#serialcorerunner)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface)
    - [Constructor](#constructor)
    - [Execution Methods](#execution-methods)
  - [Profiler Integration](#profiler-integration)
- [Design Notes](#design-notes)
- [Summary](#summary)

---

## File

`core_serial.hpp`

## Namespace

`baltazar::core`

## Overview

`core_serial.hpp` defines the serial execution engine for DAG-based workloads. This runner executes a `dag::NodeList` sequentially in the order provided by the node list. Dependency correctness is assumed to be ensured by prior topological sorting of the DAG.

Optional profiling support allows timing of task execution and wave durations.

---

## SerialCoreRunner

### Description

Serial execution engine for DAG-based workloads. Executes a `dag::NodeList` sequentially in the order provided by the node list. Dependency correctness is assumed to be ensured by prior topological sorting of the DAG.

### Template Parameters

```cpp
template <typename PROFILER_TYPE = NullProfiler>
class SerialCoreRunner;
```

- **PROFILER_TYPE** – Profiler implementation type. Defaults to `NullProfiler`.

### Constructor

```cpp
SerialCoreRunner(std::ofstream *stream = nullptr, bool profilerOn = false);
```

- Constructs a SerialCoreRunner.
- **Parameters:**
  - `stream` – Output stream used by the profiler.
  - `profilerOn` – Enables or disables profiling.
- **Note:** If PROFILER_TYPE is not `NullProfiler`, `stream` must not be null.

### Execution Methods

#### `runNodeListSerialOnce`

```cpp
template <size_t NUM_OF_NODES>
void runNodeListSerialOnce(dag::NodeList<NUM_OF_NODES> &nodes,
                           std::atomic<bool> &stopFlag);
```

- Executes a node list once, serially.
- Nodes are executed one after another in the order they appear in the node list. Each node is run immediately, and its completion is recorded before proceeding to the next node.
- **Template Parameters:**
  - `NUM_OF_NODES` – Number of nodes in the DAG.
- **Parameters:**
  - `nodes` – DAG node list to execute.
  - `stopFlag` – External flag used to interrupt execution.

#### `runNodeListSerialNTimes`

```cpp
template <size_t NUM_OF_NODES>
void runNodeListSerialNTimes(dag::NodeList<NUM_OF_NODES> &nodes,
                             std::atomic<bool> &stopFlag, size_t n);
```

- Executes a node list multiple times, serially.
- Each iteration represents one execution wave of the DAG.
- **Template Parameters:**
  - `NUM_OF_NODES` – Number of nodes in the DAG.
- **Parameters:**
  - `nodes` – DAG node list to execute.
  - `stopFlag` – External stop flag.
  - `n` – Number of execution iterations.

#### `runNodeListSerialLoop`

```cpp
template <size_t NUM_OF_NODES>
void runNodeListSerialLoop(dag::NodeList<NUM_OF_NODES> &nodes,
                           std::atomic<bool> &stopFlag);
```

- Continuously executes a node list until stopped.
- The DAG is executed repeatedly in serial waves until the stop flag becomes true.
- **Template Parameters:**
  - `NUM_OF_NODES` – Number of nodes in the DAG.
- **Parameters:**
  - `nodes` – DAG node list to execute.
  - `stopFlag` – External stop flag.

### Profiler Integration

When `BALTAZAR_PROFILELOG` is enabled, the runner automatically logs:
- Job execution times
- Wave durations (time for each complete DAG traversal)
- Total run time (cumulative time for all waves)

---

## Design Notes

- Executes nodes sequentially in the order provided by the node list
- Assumes topological sorting has been performed externally
- Supports external stop flag for graceful interruption
- Profiler integration is conditional on `BALTAZAR_PROFILELOG` compile-time flag

---

## Summary

`SerialCoreRunner` provides serial execution of DAG-based workloads with:
- Sequential node execution in topological order
- Support for single, multiple, and infinite execution modes
- Optional profiling for performance analysis
- Simpler execution model compared to parallel runner
