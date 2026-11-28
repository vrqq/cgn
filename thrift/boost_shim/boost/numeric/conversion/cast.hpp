#pragma once

#include <limits>
#include <typeinfo>

namespace boost {

template <typename To, typename From> To numeric_cast(From value) {
  const long double converted = static_cast<long double>(value);
  if (converted < static_cast<long double>(std::numeric_limits<To>::lowest()) ||
      converted > static_cast<long double>(std::numeric_limits<To>::max())) {
    throw std::bad_cast();
  }
  return static_cast<To>(value);
}

} // namespace boost
