#ifndef BALTAZAR_FUNCTION_TRAITS_HPP
#define BALTAZAR_FUNCTION_TRAITS_HPP

#include <cstddef>
#include <tuple>

namespace baltazar {
namespace utils {

// Base case
/**
 * @brief Compile-time traits for callable types.
 *
 * Provides a uniform interface for extracting the return type and argument
 * types of functions, function pointers, member functions, and functor objects
 * (including lambdas).
 *
 * @tparam T Callable type to inspect.
 *
 * @note This traits class does not support overloaded call operators or
 *       variadic lambdas.
 */
template <typename T> struct FunctionTraits;

// Function
/**
 * @brief Function type specialization.
 *
 * Extracts type information from a plain function signature.
 *
 * @tparam RET_TYPE Function return type.
 * @tparam ARGS Function argument types.
 */
template <typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE(ARGS...)> {
  using ReturnType = RET_TYPE;
  using ArgsTuple = std::tuple<ARGS...>;
  static constexpr size_t ArgsSize = sizeof...(ARGS);
};

// Function pointer
/**
 * @brief Function pointer specialization.
 *
 * Inherits traits from the corresponding function type.
 */
template <typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE (*)(ARGS...)>
    : FunctionTraits<RET_TYPE(ARGS...)> {};

// Member pointer
/**
 * @brief Const member function pointer specialization.
 *
 * Supports callable objects with a const-qualified call operator.
 */
template <typename CLASS, typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE (CLASS::*)(ARGS...) const>
    : FunctionTraits<RET_TYPE(ARGS...)> {};

/**
 * @brief Non-const member function pointer specialization.
 */
template <typename CLASS, typename RET_TYPE, typename... ARGS>
struct FunctionTraits<RET_TYPE (CLASS::*)(ARGS...)>
    : FunctionTraits<RET_TYPE(ARGS...)> {};

// Anything else
/**
 * @brief Fallback specialization for functors and lambdas.
 *
 * Deduces the callable signature via the type of `operator()`.
 *
 * @tparam F Functor or lambda type.
 *
 * @note This will fail to compile if `operator()` is overloaded.
 */
template <typename F>
struct FunctionTraits : FunctionTraits<decltype(&F::operator())> {};

} // namespace utils
} // namespace baltazar

#endif // BALTAZAR_FUNCTION_TRAITS_HPP
