# DAG (Directed Acyclic Graph) Documentation

## Contents
- [File](#file)
- [Namespace](#namespace)
- [Overview](#overview)
- [INode](#inode)
  - [Public Interface](#public-interface)
- [Node](#node)
  - [Template Parameters](#template-parameters)
  - [Public Interface](#public-interface-1)
  - [Type Aliases](#type-aliases)
- [Empty](#empty)
- [SortType](#sorttype)
- [NodeList](#nodelist)
  - [Template Parameters](#template-parameters-1)
  - [Public Interface](#public-interface-2)
- [Summary](#summary)

---

## File

`dag.hpp`

## Namespace

`baltazar::dag`

## Overview

`dag.hpp` defines the core abstractions for representing nodes in a directed acyclic graph (DAG). Each node wraps a callable object and executes it once all its dependencies have completed. The module provides both an abstract interface (`INode`) and a concrete implementation (`Node`), along with a node container (`NodeList`) that supports topological sorting and various priority-based ordering strategies.

---

## INode

### Description

Abstract interface representing a node in a directed acyclic graph. A DAG node is also a thread pool task and may be scheduled for execution once all its dependencies have completed.

### Public Interface

#### Destructor

```cpp
virtual ~INode() = default;
```

#### `isReady`

```cpp
virtual bool isReady() const = 0;
```

- Checks whether the node is ready to execute.
- **Returns:** `true` if all dependencies have completed; `false` otherwise.

#### `isDone`

```cpp
virtual bool isDone() const = 0;
```

- Checks whether the node has completed execution.

#### `setDone`

```cpp
virtual void setDone() = 0;
```

- Marks the node as completed.

#### `reset`

```cpp
virtual void reset() = 0;
```

- Resets internal readiness state.

#### `getOutputPtr`

```cpp
virtual void *getOutputPtr() = 0;
```

- Returns a pointer to the node output.
- **Returns:** Pointer to output storage, or `nullptr` for void outputs.

#### `numberOfDeps`

```cpp
virtual size_t numberOfDeps() = 0;
```

- Returns the number of dependencies.

#### `getDepAt`

```cpp
virtual INode *getDepAt(size_t index) = 0;
```

- Returns the dependency at the given index.
- **Parameters:**
  - `index` – Dependency index.

#### `setPriority`

```cpp
virtual void setPriority(size_t prio) = 0;
```

- Sets node scheduling priority.

#### `getPriority`

```cpp
virtual size_t getPriority() const = 0;
```

- Returns node scheduling priority.

#### `setDepth`

```cpp
virtual void setDepth(size_t depth) = 0;
```

- Sets node depth in the DAG.

#### `getDepth`

```cpp
virtual size_t getDepth() const = 0;
```

- Returns node depth in the DAG.

---

## Node

### Description

Concrete DAG node implementation. Each node wraps a callable object and executes it once all its dependencies have completed. Dependencies are strongly typed at compile time.

### Template Parameters

```cpp
template <size_t NUM_OF_DEPS, typename FUNCTOR>
class Node : public INode;
```

- **NUM_OF_DEPS** – Number of dependencies.
- **FUNCTOR** – Callable type executed by the node.

### Type Aliases

```cpp
using Traits = utils::FunctionTraits<FUNCTOR>;
using Output = typename Traits::ReturnType;
using Args = typename Traits::ArgsTuple;
using StorageType = std::conditional_t<std::is_void_v<Output>, struct Empty, Output>;
static constexpr size_t argsSize = Traits::ArgsSize;
```

### Public Interface

#### Constructor

```cpp
Node(const FUNCTOR &functor, size_t identifer);
Node(FUNCTOR &&functor, size_t identifer);
```

- Constructs a node from a callable.
- **Parameters:**
  - `functor` – Callable executed by the node.
  - `identifer` – Node identifier.

#### `setDependencyAt`

```cpp
template <size_t I, size_t N, typename F>
void setDependencyAt(Node<N, F> &otherNode);
```

- Sets a dependency at compile-time index `I`.
- Enforces that the dependency output type is convertible to the corresponding callable argument type.

#### `run`

```cpp
void run() const override;
```

- Executes the node callable. Must only be called when `isReady()` returns true.

#### `getIdentifier`

```cpp
[[nodiscard]] size_t getIdentifier() const override;
```

- Returns the node identifier.

---

## Empty

### Description

Placeholder type used for void-returning nodes.

```cpp
struct Empty {};
```

---

## SortType

### Description

Node sorting strategy enum.

```cpp
enum class SortType : std::uint8_t {
  Topological,
  Depth,
  Priority,
  DepthOrPriority,
  CustomPriority,
};
```

- **Topological** – Sort by topological order (dependency-based).
- **Depth** – Sort by node depth in the DAG.
- **Priority** – Sort by scheduling priority.
- **DepthOrPriority** – Sort by depth first, then by priority.
- **CustomPriority** – Sort using a custom comparison function.

---

## NodeList

### Description

Fixed-capacity container for DAG nodes. Supports topological sorting and multiple priority-based sorting strategies.

### Template Parameters

```cpp
template <size_t NUM_OF_NODES>
class NodeList;
```

- **NUM_OF_NODES** – Maximum number of nodes.

### Public Interface

#### Constructor

```cpp
NodeList() = default;
```

#### `addNode`

```cpp
void addNode(INode *node);
```

- Adds a node to the list.
- **Parameters:**
  - `node` – Node to add.

#### `getNodeAt`

```cpp
INode *getNodeAt(size_t index);
```

- Returns the node at the given index.

#### `getNumberOfNodes`

```cpp
size_t getNumberOfNodes() const;
```

- Returns the number of nodes in the list.

#### `sortNodes`

```cpp
void sortNodes(
    SortType sortType = SortType::Topological,
    std::function<bool(const INode *, const INode *)> customCompare = ...);
```

- Sorts nodes according to the given strategy.
- **Parameters:**
  - `sortType` – Sorting strategy.
  - `customCompare` – Custom comparison function (used only for `SortType::CustomPriority`).

---

## Summary

The DAG module provides:
- `INode` abstract interface for DAG nodes
- `Node` concrete implementation with strongly-typed dependencies
- `NodeList` container with topological sorting and priority-based ordering
- Support for void-returning nodes via `Empty` type
- Compile-time type safety via `FunctionTraits`
