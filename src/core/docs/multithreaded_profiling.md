# Multithreaded Profiling Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [MultiThreadedCoreProfiler](#multithreadedcoreprofiler)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface)
    - [Constructor](#constructor)
    - [Destructor](#destructor)
    - [Logging Methods](#logging-methods)
    - [Control Methods](#control-methods)
  - [Internal Implementation](#internal-implementation)
- [Design Notes](#design-notes)
- [Summary](#summary)

---

## File

`multithreaded_profiling.hpp`

## Namespace

`baltazar::core`

## Overview

`multithreaded_profiling.hpp` defines an asynchronous, multi-threaded profiler for core execution. `MultiThreadedCoreProfiler` decouples profiling I/O from execution threads by pushing profiling jobs into a lock-protected queue that is consumed by a dedicated logging thread.

This design prevents worker threads from blocking on file I/O.

---

## MultiThreadedCoreProfiler

### Description

Asynchronous, multi-threaded profiler for core execution. Decouples profiling I/O from execution threads by pushing profiling jobs into a lock-protected queue that is consumed by a dedicated logging thread.

### Template Parameters

```cpp
template <size_t QUEUE_SIZE>
class MultiThreadedCoreProfiler : public ICoreProfiler;
```

- **QUEUE_SIZE** – Maximum number of profiling jobs buffered before producers block.

### Constructor

```cpp
MultiThreadedCoreProfiler(std::ofstream *stream, bool isOn);
```

- Constructs a multi-threaded profiler.
- Spawns a background logging thread that continuously drains profiling jobs from an internal queue.
- **Parameters:**
  - `stream` – Output stream used for logging.
  - `isOn` – Enables or disables profiling.
- **Note:** `stream` must not be null.

### Destructor

```cpp
~MultiThreadedCoreProfiler();
```

- Signals the logging thread to stop and joins it before destruction.

### Logging Methods

#### `logJob`

```cpp
void logJob(threadPool::ThreadJob &job) override;
```

- Logs a completed job asynchronously.
- Pushes the job into an internal queue to be processed by the dedicated logging thread.
- This call may block if the internal queue is full.

#### `logWave`

```cpp
void logWave(microsecs waveTime, size_t waveNumber) override;
```

- Logs the duration of a completed execution wave.
- This operation is synchronous and writes directly to the output stream under mutex protection.

#### `logRun`

```cpp
void logRun(microsecs runTime) override;
```

- Logs the total runtime of a full execution run.

#### `logCustomDiff`

```cpp
void logCustomDiff(microsecs totalTime, size_t customIdentifier) override;
```

- Logs a custom timing measurement.

### Control Methods

#### `turnOn`

```cpp
void turnOn() override;
```

- Enables profiling output.
- After calling this method, logging operations will be accepted and written to the output stream.

#### `turnOff`

```cpp
void turnOff() override;
```

- Disables profiling output.
- Logging requests will be ignored until profiling is enabled again.

---

## Internal Implementation

### `shutdown`

```cpp
void shutdown();
```

- Stops the logging thread and unblocks waiting producers.

### `processQueue`

```cpp
void processQueue();
```

- Background thread function that processes queued profiling jobs.
- Continuously waits for jobs to appear in the queue, writes them to the output stream, and flushes the stream periodically.

---

## Design Notes

- Uses a dedicated logging thread to avoid blocking worker threads
- Internal queue with configurable capacity (`QUEUE_SIZE`)
- Thread-safe logging via mutex protection
- Supports graceful shutdown via `shutdown()` method

---

## Summary

`MultiThreadedCoreProfiler` provides non-blocking profiling for parallel workloads:
- Dedicated logging thread prevents I/O from blocking execution
- Configurable queue size for tuning throughput
- Thread-safe operation with mutex protection
- Integrates with the `ICoreProfiler` interface
