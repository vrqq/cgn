#pragma once

#include <string>
#include <system_error>
#include <SQLiteCpp/Exception.h>

namespace SQLite {

class ErrorCategory final : public std::error_category {
public:
    const char* name() const noexcept override {
        return "SQLite";
    }

    std::string message(int ev) const override {
        return Exception("", ev).getErrorStr();
    }
};

inline std::error_code make_error_code(int ec) noexcept {
    return std::error_code(ec, ErrorCategory{});
}

} // namespace SQLite

