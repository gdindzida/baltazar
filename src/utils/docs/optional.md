# Optional Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [Optional](#optional)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface)
    - [Constructors](#constructors)
    - [Assignment Operators](#assignment-operators)
    - [Modifiers](#modifiers)
    - [Observers](#observers)
    - [Operators](#operators)
- [Summary](#summary)

---

## File

`optional.hpp`

## Namespace

`baltazar::utils`

## Overview

`optional.hpp` provides a minimal, non-allocating optional value container. This class offers a lightweight alternative to `std::optional` for environments where the standard library is unavailable or undesirable. It conditionally stores a value of type `T` in manually managed storage.

---

## Optional

### Description

A minimal, non-allocating optional value container. Provides a lightweight alternative to `std::optional` for environments where the standard library is unavailable or undesirable.

### Template Parameters

```cpp
template <typename T>
class Optional;
```

- **T** – Type of the contained value.

**Warning:** Accessing the stored value when `has_value()` is false results in undefined behavior.

**Note:** This implementation does not support copy/move construction or assignment between Optional instances.

### Constructors

#### Default Constructor

```cpp
Optional() = default;
```

- Constructs an empty Optional.

#### Copy Value Constructor

```cpp
Optional(const T &value);
```

- Constructs an Optional containing a copy of the given value.

#### Move Value Constructor

```cpp
Optional(T &&value);
```

- Constructs an Optional containing a moved value.

### Assignment Operators

#### Copy Assignment

```cpp
Optional &operator=(const T &value);
```

- Assigns a value by copy.
- Replaces any existing value.

#### Move Assignment

```cpp
Optional &operator=(T &&value);
```

- Assigns a value by move.
- Replaces any existing value.

### Modifiers

#### `reset`

```cpp
void reset();
```

- Destroys the contained value, if any.
- After calling, the Optional is empty.

#### `has_value`

```cpp
[[nodiscard]] bool has_value() const;
```

- Checks whether the Optional contains a value.
- **Returns:** `true` if a value is present, `false` otherwise.

### Observers

#### `value` (non-const)

```cpp
T &value();
```

- Returns a reference to the contained value.

**Warning:** Calling this when no value is present is undefined behavior.

#### `value` (const)

```cpp
[[nodiscard]] const T &value() const;
```

- Returns a const reference to the contained value.

**Warning:** Calling this when no value is present is undefined behavior.

### Operators

#### Dereference Operator

```cpp
T &operator*();
const T &operator*() const;
```

- Returns a reference to the contained value.
- Equivalent to calling `value()`.

#### Member Access Operator

```cpp
T *operator->();
const T *operator->() const;
```

- Returns a pointer to the contained value.

**Warning:** Calling this when no value is present is undefined behavior.

---

## Summary

`Optional<T>` provides:
- Minimal optional implementation without dynamic allocation
- Manual storage management via raw byte array
- Support for both copy and move semantics
- Standard optional interface (has_value, value, reset)
- Pointer-like operator access (operator*, operator->)
- Suitable for embedded or standard-library-constrained environments
