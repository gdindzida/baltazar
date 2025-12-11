#ifndef BALTAZAR_MINIMAL_OPTIONAL_HPP
#define BALTAZAR_MINIMAL_OPTIONAL_HPP

#include <utility>

namespace baltazar::utils {

// NOLINTNEXTLINE
template <typename T> class Optional {
  // NOLINTNEXTLINE
  alignas(T) unsigned char m_storage[sizeof(T)];
  bool m_hasValue = false;

public:
  Optional() = default;

  // NOLINTNEXTLINE
  Optional(const T &value) {
    new (m_storage) T(value);
    // NOLINTNEXTLINE
    m_hasValue = true;
  }

  // NOLINTNEXTLINE
  Optional(T &&value) {
    new (m_storage) T(std::move(value));
    // NOLINTNEXTLINE
    m_hasValue = true;
  }

  ~Optional() { reset(); }

  Optional &operator=(const T &value) {
    reset();
    new (m_storage) T(value);
    m_hasValue = true;
    return *this;
  }

  Optional &operator=(T &&value) {
    reset();
    new (m_storage) T(std::move(value));
    m_hasValue = true;
    return *this;
  }

  void reset() {
    if (m_hasValue) {
      getPointer()->~T();
      m_hasValue = false;
    }
  }

  [[nodiscard]] bool has_value() const { return m_hasValue; }

  T &value() { return *getPointer(); }

  [[nodiscard]] const T &value() const { return *getPointer(); }

  T &operator*() { return value(); }

  const T &operator*() const { return value(); }

  T *operator->() { return getPointer(); }

  const T *operator->() const { return getPointer(); }

private:
  // NOLINTNEXTLINE
  T *getPointer() { return reinterpret_cast<T *>(m_storage); }

  // NOLINTNEXTLINE
  const T *getPointer() const { return reinterpret_cast<const T *>(m_storage); }
};

} // namespace baltazar::utils

#endif // BALTAZAR_MINIMAL_OPTIONAL_HPP
