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
        - clang check
            ```
            📊 Clang-Tidy Warning Summary for temp/tidy.log
            -------------------------------------------------
            Total warnings (lines with 'warning:'): 18

            Per-check counts:
            -----------------
            clang-analyzer-deadcode.DeadStores            6
            clang-analyzer-core.NonNullParamChecker       4
            cppcoreguidelines-special-member-functions    2
            performance-enum-size                         2
            cppcoreguidelines-pro-type-vararg             1
            nodiscard                                     1
            readability-function-cognitive-complexity     1
            readability-identifier-length                 1
            -------------------------------------------------
            Tip: disable specific checks in your .clang-tidy via:
                  Checks: '-check-name'
            ```
        - github actions
        - test benchmarks
    - Docs
        - doxygen comments for the api
        - profiling docs
        - github readme
    - Test
        - investigate how to test
        - select platforms to test
        - run build, test, benchmarks and examples on each 
    - DAG visualisation 
        - if input parameter is reference strip the reference
        - implement read and write to yaml functions 
        - write python script for yaml visualisation 

- Planned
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
 


