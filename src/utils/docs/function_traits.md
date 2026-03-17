# Function Traits Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [FunctionTraits](#functiontraits)
  - [Primary Template](#primary-template)
  - [Function Specialization](#function-specialization)
  - [Function Pointer Specialization](#function-pointer-specialization)
  - [Member Pointer Specializations](#member-pointer-specializations)
  - [Functor/Lambda Specialization](#functorlambda-specialization)
- [Type Aliases](#type-aliases)
- [Summary](#summary)

---

## File

`function_traits.hpp`

## Namespace

`baltazar::utils`

## Overview

`function_traits.hpp` provides compile-time traits for callable types. It offers a uniform interface for extracting the return type and argument types of functions, function pointers, member functions, and functor objects (including lambdas).

---

## FunctionTraits

### Description

Compile-time traits for callable types. Provides a uniform interface for extracting the return type and argument types.

### Primary Template

```cpp
template <typename T>
struct FunctionTraits;
```

Base template. Specializations are provided for different callable types.

---

### Function Specialization

```cpp
template <typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE(ARGS...)>;
```

Extracts type information from a plain function signature.

**Type Aliases:**
```cpp
using ReturnType = RET_TYPE;
using ArgsTuple = std::tuple<ARGS...>;
static constexpr size_t ArgsSize = sizeof...(ARGS);
```

---

### Function Pointer Specialization

```cpp
template <typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE (*)(ARGS...)>;
```

Inherits traits from the corresponding function type.

---

### Member Pointer Specializations

```cpp
template <typename CLASS, typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE (CLASS::*)(ARGS...) const>;

template <typename CLASS, typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE (CLASS::*)(ARGS...)>;
```

Supports callable objects with const-qualified and non-const member function pointers.

---

### Functor/Lambda Specialization

```cpp
template <typename F>
struct FunctionTraits : FunctionTraits<decltype(&F::operator())> {};
```

Fallback specialization for functors and lambdas. Deduces the callable signature via the type of `operator()`.

**Note:** This will fail to compile if `operator()` is overloaded.

---

## Type Aliases

The following type aliases are available for each specialization:

| Alias | Description |
|-------|-------------|
| `ReturnType` | The return type of the callable |
| `ArgsTuple` | A `std::tuple` containing the argument types |
| `ArgsSize` | The number of arguments (compile-time constant) |

---

## Summary

`FunctionTraits` provides:
- Uniform interface for extracting callable type information
- Support for functions, function pointers, member functions
- Support for functors and lambdas
- Compile-time `ArgsSize` for parameter pack operations
- Type-safe tuple-based argument storage
