#include <cgn>
#include "abseil-src.h"

// Abseil LTS 20260817.0
git("abseil-cpp.git", x) {
    x.repo = "https://github.com/abseil/abseil-cpp.git";
    x.commit_id = "2065f4ded0558c6f89fee67c8e5228feb4eb960e";
    x.dest_dir = "repo";
}

// Register the component source targets parsed from Abseil's CMake metadata.
// The actual build is performed entirely by CGN's native C++ rules.
#include "abseil-target_define.hxx"

cxx_sources("abseil-cpp_headers", x) {
    x.pub.include_dirs = {"repo"};
}

cxx_static("abseil-cpp_static", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "abseil-cpp.lib" : "libabseil-cpp.a";
    x.add_dep(":abseil-cpp_sources", cxx::inherit);
}

cxx_shared("abseil-cpp_shared", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "abseil-cpp.dll" : "libabseil-cpp.so";
    x.defines = {"ABSL_BUILD_DLL"};
    x.pub.defines = {"ABSL_CONSUME_DLL"};
    x.add_dep(":abseil-cpp_shared_sources", cxx::inherit);
}

alias("abseil-cpp", x) {
    x.actual_label = ":abseil-cpp_static";
}
