#pragma once

#include <string>
#include <vector>

namespace boost {

template <typename Char> class char_separator {
public:
  explicit char_separator(const Char* separators) : separators_(separators) {}
  bool matches(Char value) const {
    return separators_.find(value) != std::basic_string<Char>::npos;
  }

private:
  std::basic_string<Char> separators_;
};

template <typename Separator> class tokenizer {
public:
  using const_iterator = typename std::vector<std::string>::const_iterator;

  tokenizer(const std::string& input, const Separator& separator) {
    std::size_t begin = 0;
    for (std::size_t index = 0; index <= input.size(); ++index) {
      if (index == input.size() || separator.matches(input[index])) {
        if (index != begin)
          tokens_.emplace_back(input.substr(begin, index - begin));
        begin = index + 1;
      }
    }
  }

  const_iterator begin() const { return tokens_.begin(); }
  const_iterator end() const { return tokens_.end(); }

private:
  std::vector<std::string> tokens_;
};

} // namespace boost
