#ifndef BALTAZAR_DAG_API
#define BALTAZAR_DAG_API

#include "../../src/dag/dag.hpp"

namespace baltazar {

/**
 * @brief Public alias for a DAG node interface.
 *
 * Represents a unit of work in a directed acyclic graph.
 * Nodes can be scheduled for execution once all their
 * dependencies have completed.
 *
 * @see dag::INode
 */
using INode = dag::INode;

/**
 * @brief Public alias for a typed DAG node.
 *
 * Represents a DAG node backed by a callable object whose
 * arguments correspond to the outputs of its dependencies.
 *
 * @tparam NUM_OF_EDGES Number of dependencies.
 * @tparam FUNCTOR Callable type executed by the node.
 *
 * @see dag::Node
 */
template <size_t NUM_OF_EDGES, typename FUNCTOR>
using Node = dag::Node<NUM_OF_EDGES, FUNCTOR>;

/**
 * @brief Node sorting strategies.
 *
 * Defines how nodes are ordered before execution.
 *
 * @see dag::SortType
 */
using SortType = dag::SortType;

/**
 * @brief Container for managing a fixed set of DAG nodes.
 *
 * Provides node storage, traversal, and sorting facilities.
 *
 * @tparam NUM_OF_NODES Maximum number of nodes.
 *
 * @see dag::NodeList
 */
template <size_t NUM_OF_NODES> using NodeList = dag::NodeList<NUM_OF_NODES>;

} // namespace baltazar

#endif
