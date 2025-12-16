#ifndef BALTAZAR_MINIMAL_OPTIONAL_HPP
#define BALTAZAR_MINIMAL_OPTIONAL_HPP

#include <utility>

namespace baltazar::utils {

/**
 * @brief Minimal, non-allocating optional value container.
 *
 * This class provides a lightweight alternative to `std::optional` for
 * environments where the standard library is unavailable or undesirable.
 * It conditionally stores a value of type `T` in manually managed storage.
 *
 * @tparam T Type of the contained value.
 *
 * @warning Accessing the stored value when @ref has_value() is false results
 *          in undefined behavior.
 * @note This implementation does not support copy/move construction or
 *       assignment between Optional instances.
 */
// NOLINTNEXTLINE
template <typename T> class Optional {
  /** Raw storage for the contained value. */
  // NOLINTNEXTLINE
  alignas(T) unsigned char m_storage[sizeof(T)];
  bool m_hasValue = false;

public:
  /**
   * @brief Constructs an empty Optional.
   */
  Optional() = default;

  /**
   * @brief Constructs an Optional containing a copy of @p value.
   *
   * @param value Value to store.
   */
  // NOLINTNEXTLINE
  Optional(const T &value) {
    new (m_storage) T(value);
    // NOLINTNEXTLINE
    m_hasValue = true;
  }

  /**
   * @brief Constructs an Optional containing a moved value.
   *
   * @param value Value to store.
   */
  // NOLINTNEXTLINE
  Optional(T &&value) {
    new (m_storage) T(std::move(value));
    // NOLINTNEXTLINE
    m_hasValue = true;
  }

  /**
   * @brief Destroys the Optional and the contained value if present.
   */
  ~Optional() { reset(); }

  /**
   * @brief Assigns a value by copy.
   *
   * Replaces any existing value.
   *
   * @param value Value to assign.
   * @return Reference to this Optional.
   */
  Optional &operator=(const T &value) {
    reset();
    new (m_storage) T(value);
    m_hasValue = true;
    return *this;
  }

  /**
   * @brief Assigns a value by move.
   *
   * Replaces any existing value.
   *
   * @param value Value to assign.
   * @return Reference to this Optional.
   */
  Optional &operator=(T &&value) {
    reset();
    new (m_storage) T(std::move(value));
    m_hasValue = true;
    return *this;
  }

  /**
   * @brief Destroys the contained value, if any.
   */
  void reset() {
    if (m_hasValue) {
      getPointer()->~T();
      m_hasValue = false;
    }
  }

  /**
   * @brief Destroys the contained value, if any.
   */
  [[nodiscard]] bool has_value() const { return m_hasValue; }

  /**
   * @brief Returns a reference to the contained value.
   *
   * @return Reference to the stored value.
   *
   * @warning Calling this when no value is present is undefined behavior.
   */
  T &value() { return *getPointer(); }

  /**
   * @brief Returns a const reference to the contained value.
   *
   * @return Const reference to the stored value.
   *
   * @warning Calling this when no value is present is undefined behavior.
   */
  [[nodiscard]] const T &value() const { return *getPointer(); }

  /**
   * @brief Dereference operator.
   *
   * Equivalent to calling @ref value().
   */
  T &operator*() { return value(); }

  /**
   * @brief Const dereference operator.
   *
   * Equivalent to calling @ref value().
   */
  const T &operator*() const { return value(); }

  /**
   * @brief Member access operator.
   *
   * @return Pointer to the stored value.
   *
   * @warning Calling this when no value is present is undefined behavior.
   */
  T *operator->() { return getPointer(); }

  /**
   * @brief Const member access operator.
   *
   * @return Pointer to the stored value.
   *
   * @warning Calling this when no value is present is undefined behavior.
   */
  const T *operator->() const { return getPointer(); }

private:
  /**
   * @brief Returns a pointer to the stored value.
   */
  // NOLINTNEXTLINE
  T *getPointer() { return reinterpret_cast<T *>(m_storage); }

  /**
   * @brief Returns a const pointer to the stored value.
   */
  // NOLINTNEXTLINE
  const T *getPointer() const { return reinterpret_cast<const T *>(m_storage); }
};

} // namespace baltazar::utils

#endif // BALTAZAR_MINIMAL_OPTIONAL_HPP
