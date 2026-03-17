# Profiling Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [Type Aliases](#type-aliases)
- [Logging Functions](#logging-functions)
  - [logJobFunction](#logjobfunction)
  - [logWaveFunction](#logwavefunction)
  - [logRunFunction](#logrunfunction)
  - [logCustomDurationFunction](#logcustomdurationfunction)
- [Profiler Interfaces](#profiler-interfaces)
  - [ICoreProfiler](#icoreprofiler)
  - [SingleThreadedCoreProfiler](#singlethreadedcoreprofiler)
  - [NullProfiler](#nullprofiler)
- [Summary](#summary)

---

## File

`profiling.hpp`

## Namespace

`baltazar::core`

## Overview

`profiling.hpp` defines the core profiling abstractions and implementations for the Baltazar execution framework. It provides interfaces for logging execution metrics such as jobs, waves, runs, and custom timing events, along with both synchronous and no-op profiler implementations.

---

## Type Aliases

### `microsecs`

```cpp
using microsecs = std::chrono::microseconds;
```

Time unit used for profiling durations.

---

## Logging Functions

### `logJobFunction`

```cpp
inline void logJobFunction(std::ofstream &ofs, threadPool::ThreadJob &job);
```

Logs a completed thread job. Produces a single CSV-like line describing scheduling, execution, and synchronization delays.

**Output format:**
```
J, <task_id>, <job_id>, <thread_id>, <scheduled_delay_us>, <execution_time_us>, <sync_wait_time_us>
```

**Parameters:**
- `ofs` – Output stream.
- `job` – Completed thread job.

**Note:** Only active when `BALTAZAR_PROFILELOG` is enabled.

### `logWaveFunction`

```cpp
inline void logWaveFunction(std::ofstream &ofs, size_t waveNumber, microsecs duration);
```

Logs the duration of a completed execution wave.

**Output format:**
```
W, <wave_number>, <duration_us>
```

**Parameters:**
- `ofs` – Output stream.
- `waveNumber` – Wave index.
- `duration` – Wave execution duration.

### `logRunFunction`

```cpp
inline void logRunFunction(std::ofstream &ofs, microsecs duration);
```

Logs the total runtime of a full execution.

**Output format:**
```
R, <duration_us>
```

**Parameters:**
- `ofs` – Output stream.
- `duration` – Total runtime.

### `logCustomDurationFunction`

```cpp
inline void logCustomDurationFunction(std::ofstream &ofs, size_t identifer, microsecs duration);
```

Logs a custom duration measurement.

**Output format:**
```
C, <identifier>, <duration_us>
```

**Parameters:**
- `ofs` – Output stream.
- `identifer` – User-defined identifier.
- `duration` – Measured duration.

---

## Profiler Interfaces

### ICoreProfiler

Abstract interface for core profilers. Defines a unified API for logging execution metrics.

```cpp
class ICoreProfiler {
public:
  virtual ~ICoreProfiler() = default;

  virtual void logJob(threadPool::ThreadJob &job) = 0;
  virtual void logWave(microsecs waveTime, size_t waveNumber) = 0;
  virtual void logRun(microsecs runTime) = 0;
  virtual void logCustomDiff(microsecs totalTime, size_t customIdentifier) = 0;
  virtual void turnOn() = 0;
  virtual void turnOff() = 0;
};
```

**Methods:**
- `logJob` – Logs a completed thread job.
- `logWave` – Logs a completed execution wave.
- `logRun` – Logs total execution runtime.
- `logCustomDiff` – Logs a custom timing difference.
- `turnOn` – Enables profiling output.
- `turnOff` – Disables profiling output.

---

### SingleThreadedCoreProfiler

Synchronous, single-threaded profiler implementation. Profiling data is written directly to the output stream from the calling thread.

```cpp
template <size_t QUEUE_SIZE>
class SingleThreadedCoreProfiler : public ICoreProfiler;
```

**Template Parameters:**
- `QUEUE_SIZE` – Number of jobs written before flushing the stream.

**Constructor:**
```cpp
SingleThreadedCoreProfiler(std::ofstream *stream, bool isOn);
```

- **Parameters:**
  - `stream` – Output stream for profiling data.
  - `isOn` – Enables or disables profiling.

**Note:** Suitable for serial execution or debugging.

---

### NullProfiler

No-op profiler implementation. Discards all profiling calls with zero runtime overhead. Useful when profiling is disabled.

```cpp
class NullProfiler : public ICoreProfiler;
```

All methods are no-ops. Construct with:
```cpp
NullProfiler(std::ofstream *stream, bool isOn);
```

---

## Summary

The profiling system provides:
- CSV-like logging format for job, wave, run, and custom timing data
- Abstract `ICoreProfiler` interface for custom implementations
- `SingleThreadedCoreProfiler` for synchronous profiling
- `NullProfiler` for zero-overhead disabled profiling
- Helper functions for formatting log output
