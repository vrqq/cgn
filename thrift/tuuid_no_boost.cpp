#include <thrift/TUuid.h>

#include <algorithm>

namespace apache {
namespace thrift {
namespace {

int hex_value(char value) {
  if (value >= '0' && value <= '9')
    return value - '0';
  if (value >= 'a' && value <= 'f')
    return value - 'a' + 10;
  if (value >= 'A' && value <= 'F')
    return value - 'A' + 10;
  return -1;
}

} // namespace

TUuid::TUuid(const std::string& input) noexcept {
  std::fill(begin(), end(), 0);

  std::string value = input;
  if (value.size() >= 2 && value.front() == '{' && value.back() == '}')
    value = value.substr(1, value.size() - 2);

  std::string compact;
  compact.reserve(32);
  for (std::size_t index = 0; index < value.size(); ++index) {
    if (value[index] == '-') {
      if (value.size() != 36 ||
          (index != 8 && index != 13 && index != 18 && index != 23))
        return;
      continue;
    }
    compact.push_back(value[index]);
  }
  if (compact.size() != 32)
    return;

  uint8_t parsed[16] = {};
  for (std::size_t index = 0; index < 16; ++index) {
    const int high = hex_value(compact[index * 2]);
    const int low = hex_value(compact[index * 2 + 1]);
    if (high < 0 || low < 0)
      return;
    parsed[index] = static_cast<uint8_t>((high << 4) | low);
  }
  std::copy(std::begin(parsed), std::end(parsed), begin());
}

bool TUuid::is_nil() const noexcept {
  return std::all_of(begin(), end(), [](uint8_t value) { return value == 0; });
}

std::string to_string(const TUuid& value) {
  static constexpr char digits[] = "0123456789abcdef";
  std::string result;
  result.reserve(36);
  for (std::size_t index = 0; index < value.size(); ++index) {
    if (index == 4 || index == 6 || index == 8 || index == 10)
      result.push_back('-');
    result.push_back(digits[value.data()[index] >> 4]);
    result.push_back(digits[value.data()[index] & 0x0f]);
  }
  return result;
}

} // namespace thrift
} // namespace apache
