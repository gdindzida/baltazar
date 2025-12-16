#ifndef BALTAZAR_DAG_HPP
#define BALTAZAR_DAG_HPP

#include "../thread_pool/thread_task.hpp"
#include "../utils/function_traits.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <functional>
#include <tuple>
#include <type_traits>
#include <unistd.h>
#include <utility>

namespace baltazar::dag {

/**
 * @brief Forward declaration of a DAG node.
 *
 * @tparam NUM_OF_EDGES Number of dependencies of the node.
 * @tparam FUNCTOR Callable type executed by the node.
 */
template <size_t NUM_OF_EDGES, typename FUNCTOR> class Node;

/**
 * @brief Forward declaration of a node container.
 *
 * @tparam NUM_OF_NODES Maximum number of nodes.
 */
template <size_t NUM_OF_NODES> class NodeList;

/**
 * @brief Abstract interface representing a node in a directed acyclic graph.
 *
 * A DAG node is also a thread pool task and may be scheduled for execution
 * once all its dependencies have completed.
 */
// NOLINTNEXTLINE
class INode : public threadPool::IThreadTask {
public:
  virtual ~INode() = default;

  /**
   * @brief Checks whether the node is ready to execute.
   *
   * @return true if all dependencies have completed; false otherwise.
   */
  virtual bool isReady() const = 0;

  /**
   * @brief Checks whether the node has completed execution.
   */
  virtual bool isDone() const = 0;

  /**
   * @brief Marks the node as completed.
   */
  virtual void setDone() = 0;

  /**
   * @brief Resets internal readiness state.
   */
  virtual void reset() = 0;

  /**
   * @brief Returns a pointer to the node output.
   *
   * @return Pointer to output storage, or nullptr for void outputs.
   */
  virtual void *getOutputPtr() = 0;

  /**
   * @brief Returns the number of dependencies.
   */
  virtual size_t numberOfDeps() = 0;

  /**
   * @brief Returns the dependency at the given index.
   *
   * @param index Dependency index.
   */
  virtual INode *getDepAt(size_t index) = 0;

  /**
   * @brief Sets node scheduling priority.
   */
  virtual void setPriority(size_t prio) = 0;

  /**
   * @brief Returns node scheduling priority.
   */

  virtual size_t getPriority() const = 0;

  /**
   * @brief Sets node depth in the DAG.
   */
  virtual void setDepth(size_t depth) = 0;

  /**
   * @brief Returns node depth in the DAG.
   */
  virtual size_t getDepth() const = 0;

protected:
  /** Returns whether the node is currently active during DFS. */
  virtual bool isActive() = 0;

  /** Returns whether the node has been visited during DFS. */
  virtual bool isVisited() = 0;

  /** Marks the node as visited. */
  virtual void setVisited() = 0;

  /** Marks the node as active. */
  virtual void activate() = 0;

  /** Marks the node as inactive. */
  virtual void deactivate() = 0;

  /** Resets the visited state. */
  virtual void resetVisited() = 0;

private:
  template <size_t N, typename F> friend class Node;
  template <size_t N> friend class NodeList;
};

/**
 * @brief Placeholder type used for void-returning nodes.
 */
struct Empty {};

/**
 * @brief Concrete DAG node implementation.
 *
 * Each node wraps a callable object and executes it once all its dependencies
 * have completed. Dependencies are strongly typed at compile time.
 *
 * @tparam NUM_OF_DEPS Number of dependencies.
 * @tparam FUNCTOR Callable type executed by the node.
 */
template <size_t NUM_OF_DEPS, typename FUNCTOR> class Node : public INode {
public:
  /** Function traits of the callable. */
  using Traits = utils::FunctionTraits<FUNCTOR>;

  /** Return type. */
  using Output = typename Traits::ReturnType;

  /** Tuple of argument types. */
  using Args = typename Traits::ArgsTuple;

  /** Storage type for output (Empty if void). */
  using StorageType =
      std::conditional_t<std::is_void_v<Output>, struct Empty, Output>;

  /** Number of arguments required by the callable. */
  static constexpr size_t argsSize = Traits::ArgsSize;

  /**
   * @brief Constructs a node from a callable.
   *
   * @param functor Callable executed by the node.
   * @param identifer Node identifier.
   */
  Node(const FUNCTOR &functor, size_t identifer)
      : m_functor(functor), m_identifier(identifer) {
    for (int i = 0; i < NUM_OF_DEPS; i++) {
      m_deps[i] = nullptr;
    }
  }

  /**
   * @brief Constructs a node from a movable callable.
   */
  Node(FUNCTOR &&functor, size_t identifer)
      : m_functor(std::move(functor)), m_identifier(identifer) {
    for (int i = 0; i < NUM_OF_DEPS; i++) {
      m_deps[i] = nullptr;
    }
  }

  /**
   * @brief Sets a dependency at compile-time index @p I.
   *
   * Enforces that the dependency output type is convertible to the
   * corresponding callable argument type.
   *
   * @tparam I Dependency index.
   * @tparam N Dependency node edge count.
   * @tparam F Dependency callable type.
   */
  template <size_t I, size_t N, typename F>
  void setDependencyAt(Node<N, F> &otherNode) {
    static_assert((I >= 0) && (I < NUM_OF_DEPS), "Index is out of bounds.");

    using OtherTraits = utils::FunctionTraits<F>;
    using OtherOutput = typename OtherTraits::ReturnType;
    using ArgType = std::tuple_element_t<I, Args>;

    static_assert(std::is_convertible_v<ArgType, OtherOutput>,
                  "Argument type doesn't match output type of edge node.");

    m_deps[I] = &otherNode;
  }

  /** @copydoc INode::isReady */
  bool isReady() const override {
    if (NUM_OF_DEPS == 0) {
      return true;
    }

    if (m_ready) {
      return m_ready;
    }

    m_ready = true;
    for (int i = 0; i < NUM_OF_DEPS; i++) {
      assert(m_deps[i] != nullptr && "One dependency is not set!");
      if (!m_deps[i]->isDone()) {
        m_ready = false;
      }
    }

    return m_ready;
  }

  /** @copydoc INode::reset */
  void reset() override { m_ready = false; }

  /** @copydoc INode::getOutputPtr */
  void *getOutputPtr() override {
    if constexpr (std::is_void_v<Output>) {
      return nullptr;
    } else {
      return &m_output;
    }
  }

  /** @copydoc INode::getDepAt */
  INode *getDepAt(size_t index) override {
    assert(index < NUM_OF_DEPS && "Index out of bounds!");
    return m_deps[index];
  }

  /** @copydoc INode::numberOfDeps */
  size_t numberOfDeps() override { return NUM_OF_DEPS; }

  /** @copydoc INode::setPriority */
  void setPriority(size_t prio) override { m_prio = prio; }

  /** @copydoc INode::getPriority */
  size_t getPriority() const override { return m_prio; }

  /** @copydoc INode::isDone */
  bool isDone() const override { return m_done; }

  /** @copydoc INode::setDone */
  void setDone() override { m_done = true; }

  /** @copydoc INode::setDepth */
  void setDepth(size_t depth) override { m_depth = depth; }

  /** @copydoc INode::getDepth */
  size_t getDepth() const override { return m_depth; }

  /**
   * @brief Executes the node callable.
   *
   * Must only be called when @ref isReady() returns true.
   */
  void run() const override {
    assert(this->isReady() && "Node is not ready to run!");
    runImpl(std::make_index_sequence<argsSize>{});
  }

  /** @copydoc threadPool::IThreadTask::getIdentifier */
  [[nodiscard]] size_t getIdentifier() const override { return m_identifier; }

protected:
  bool isActive() override { return m_active; }

  bool isVisited() override { return m_visited; }

  void setVisited() override { m_visited = true; }

  void activate() override { m_active = true; }

  void deactivate() override { m_active = false; }

  void resetVisited() override { m_visited = false; }

private:
  /**
   * @brief Invokes the callable with dependency outputs.
   */
  // NOLINTNEXTLINE
  template <std::size_t... Is> void runImpl(std::index_sequence<Is...>) const {
    if constexpr (!std::is_void_v<Output>) {
      m_output = m_functor(*static_cast<std::tuple_element_t<Is, Args> *>(
          m_deps[Is]->getOutputPtr())...);
    } else {
      m_functor(*static_cast<std::tuple_element_t<Is, Args> *>(
          m_deps[Is]->getOutputPtr())...);
    }
  }

  mutable FUNCTOR m_functor;
  std::array<INode *, NUM_OF_DEPS> m_deps;
  mutable bool m_ready{false};
  mutable StorageType m_output;
  bool m_active{false};
  bool m_visited{false};
  bool m_done{false};
  bool m_scheduled{false};
  size_t m_depth{0};
  size_t m_prio{0};
  size_t m_identifier;
};

/**
 * @brief Node sorting strategy.
 */
enum class SortType : std ::uint8_t {
  Topological,
  Depth,
  Priority,
  DepthOrPriority,
  CustomPriority,
};

/**
 * @brief Fixed-capacity container for DAG nodes.
 *
 * Supports topological sorting and multiple priority-based sorting strategies.
 *
 * @tparam NUM_OF_NODES Maximum number of nodes.
 */
template <size_t NUM_OF_NODES> class NodeList {
public:
  NodeList() = default;

  /**
   * @brief Adds a node to the list.
   *
   * @param node Node to add.
   */
  void addNode(INode *node) {
    assert(m_size < NUM_OF_NODES && "Index out of bounds!");
    m_nodes[m_size] = node;
    m_size++;
  }

  /**
   * @brief Returns the node at the given index.
   */
  INode *getNodeAt(size_t index) {
    assert(index < m_size && "Index out of bounds!");
    return m_nodes[index];
  }

  /**
   * @brief Returns the number of nodes in the list.
   */
  size_t getNumberOfNodes() const { return m_size; }

  /**
   * @brief Sorts nodes according to the given strategy.
   *
   * @param sortType Sorting strategy.
   * @param customCompare Custom comparison function (used only for
   *        SortType::CustomPriority).
   */
  void sortNodes(
      SortType sortType = SortType::Topological,
      std::function<bool(const INode *, const INode *)> customCompare =
          [](const INode *, const INode *) { return false; }) {
    std::array<INode *, NUM_OF_NODES> sortedNodes{};
    size_t sortedNodesSize{0};

    for (size_t nodeIndex = 0; nodeIndex < m_size; nodeIndex++) {
      INode *currentNode = m_nodes[nodeIndex];
      dfs(currentNode, sortedNodes, sortedNodesSize);
    }

    if (sortType == SortType::Depth) {
      std::sort(sortedNodes.begin(), sortedNodes.end(),
                [](const INode *nodeA, const INode *nodeB) {
                  return nodeA->getDepth() < nodeB->getDepth();
                });
    }

    if (sortType == SortType::Priority) {
      std::sort(sortedNodes.begin(), sortedNodes.end(),
                [](const INode *nodeA, const INode *nodeB) {
                  return nodeA->getPriority() > nodeB->getPriority();
                });
    }

    if (sortType == SortType::DepthOrPriority) {
      std::sort(sortedNodes.begin(), sortedNodes.end(),
                [](const INode *nodeA, const INode *nodeB) {
                  if (nodeA->getDepth() != nodeB->getDepth()) {
                    return nodeA->getDepth() < nodeB->getDepth();
                  }
                  return nodeA->getPriority() > nodeB->getPriority();
                });
    }

    if (sortType == SortType::CustomPriority) {
      assert(customCompare != nullptr && "Custom priority provided is null!");
      std::sort(sortedNodes.begin(), sortedNodes.end(), customCompare);
    }

    assert(sortedNodesSize == m_size &&
           "Fatal error: Sorted and initial array sizes do not match!");
    for (size_t nodeIndex = 0; nodeIndex < sortedNodesSize; nodeIndex++) {
      m_nodes[nodeIndex] = sortedNodes[nodeIndex];
      m_nodes[nodeIndex]->resetVisited();
    }
  }

private:
  /**
   * @brief Depth-first traversal used for topological sorting.
   *
   * Detects cycles and computes node depth.
   */
  void dfs(INode *node, std::array<INode *, NUM_OF_NODES> &sortedNodes,
           size_t &sortedNodesSize) const {
    assert(!node->isActive() && "Cycle in graph detected!");

    if (node->isVisited()) {
      return;
    }

    node->setVisited();
    node->activate();
    if (node->numberOfDeps() > 0) {
      for (int depIndex = 0; depIndex < node->numberOfDeps(); ++depIndex) {
        auto *depNode = node->getDepAt(depIndex);
        dfs(depNode, sortedNodes, sortedNodesSize);
        node->setDepth(std::max(node->getDepth(), depNode->getDepth() + 1UL));
      }
    }
    node->deactivate();
    sortedNodes[sortedNodesSize] = node;
    sortedNodesSize++;
  }

  std::array<INode *, NUM_OF_NODES> m_nodes;
  size_t m_size{0};
};

} // namespace baltazar::dag

#endif // BALTAZAR_DAG_HPP
