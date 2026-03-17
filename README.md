# baltazar

![Not sure about this logo but it is ok for now :)](assets/logo.png)

Baltazar is lightweight data processing pipeline. Each task is represented as node in directed acyclic graph (DAG) which
can be executed in parallel by the thread pool or in sequence. Sequence of execution/scheduling is determined by
topological sort of DAG.

## How to use library
TODO

### Examples
Refer to examples/simple.cpp and examples/parallel.cpp

TODO

### How to profile
Refer to examples/profiling.cpp.

TODO

## Contributing

### Branching

Recommended Branch Prefixes:

Prefix	Use For
feature/	New features
fix/	Bug fixes
hotfix/	Critical production fixes
chore/	Routine tasks, maintenance
docs/	Documentation updates
refactor/	Code restructuring
test/	Adding/modifying tests

### How to build, run & debug

#### Setup

- Install:
    - cmake
    - clang, clang-tidy, clang-format
    - python3
- Setup baltazar controller alias (not mandatory but then full path is needed)
    - ```
      echo "alias baltazar='python scripts/baltazar_controller.py'" | tee -a ~/.bashrc
      source ~/.bashrc
      ```


#### How to use baltazar controller

##### List targets
Listing all available targets:
```
baltazar list
```

##### Building targets
Call baltazar controller with following args to build all configs (debug & release):
```
baltazar build --config=all
```

"build" command by default only builds debug config.
Add "--target" config if you want to build specific target from listed ones.
```
baltazar build --config=all --target=<some target>
```

##### Running targets
Call baltazar controller with following args to run a target:
```
baltazar run --config=<some config> --target<some target>
```
Run command can only be used with specific target and cannot run all targets.
To build and run replace "run" with "build_and_run".


##### Running tests
Call baltazar controller with following args to run all tests:
```
baltazar test
```
To test specific test add "--target=\<some target ending with _test\>".
To build and test replace "test" with "build_and_test".

### Roadmap

#### Releases

- MVP ~ oct - dec???
- 1.0 - ???

#### Work packages

- MVP
    - CI/CD
        - github actions
        - test benchmarks
    - Docs
        - profiling docs
        - github readme
    - Test
        - select platforms to test
        - run build, test, benchmarks and examples on each 
        - create profling test
    - DAG visualisation 
        - implement read and write to yaml functions 
        - write python script for yaml visualisation 

- Planned
    - Features
        - implement pipelining
    - Python api
        - implement dynamic node
        - pybind
        - setup pybind build with default and custom size parameters
    - QNX & FreeRtos
        - investigate how to build for them
        - ...?
    - Acceleration 
        - investigate how to add gpu accelerated support 
        - ...?
    - Issues
        - Rename PROFILELOG nad DEBUGLOG to BALTAZAR_*LOG
        - remove nullthreadtask if not used as global const
        - use std::optional instead
        - [dag.h] if input parameter is reference strip the reference
        - resolve TODOs
        - remove unused profiler override from core runners
        - rename scheduleTask and tryScheduleTask with scheduleJob and tryScheduleJob
 


