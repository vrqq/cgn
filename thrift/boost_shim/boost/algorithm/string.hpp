#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace boost {

inline bool iequals(const std::string& left, const std::string& right) {
  return left.size() == right.size() &&
         std::equal(left.begin(), left.end(), right.begin(),
                    [](unsigned char a, unsigned char b) {
                      return std::tolower(a) == std::tolower(b);
                    });
}

inline bool iequals(const std::string& left, const char* right) {
  return iequals(left, std::string(right));
}

inline bool iends_with(const char* input, const char* suffix) {
  const std::string value(input);
  const std::string ending(suffix);
  if (ending.size() > value.size())
    return false;
  return std::equal(ending.rbegin(), ending.rend(), value.rbegin(),
                    [](unsigned char a, unsigned char b) {
                      return std::tolower(a) == std::tolower(b);
                    });
}

class any_of_predicate {
public:
  explicit any_of_predicate(std::string values) : values_(std::move(values)) {}
  bool operator()(char value) const {
    return values_.find(value) != std::string::npos;
  }

private:
  std::string values_;
};

inline any_of_predicate is_any_of(const char* values) {
  return any_of_predicate(values);
}

template <typename Predicate>
void split(std::vector<std::string>& output, const char* input,
           const Predicate& predicate) {
  const std::string value(input);
  std::size_t begin = 0;
  for (std::size_t index = 0; index <= value.size(); ++index) {
    if (index == value.size() || predicate(value[index])) {
      output.emplace_back(value.substr(begin, index - begin));
      begin = index + 1;
    }
  }
}

inline std::string trim_copy(const std::string& input) {
  const auto first = std::find_if_not(input.begin(), input.end(),
                                      [](unsigned char value) {
                                        return std::isspace(value) != 0;
                                      });
  const auto last = std::find_if_not(input.rbegin(), input.rend(),
                                     [](unsigned char value) {
                                       return std::isspace(value) != 0;
                                     }).base();
  return first < last ? std::string(first, last) : std::string();
}

} // namespace boost
