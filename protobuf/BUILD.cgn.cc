#include <cgn>
#include "file_list.cgn.h"

// v36.2
git("protobuf.git", x) {
    x.repo = "https://github.com/protocolbuffers/protobuf.git";
    x.commit_id = "2c74169b34066ceb8ddb6b882fcb3fb32d737a55";
    x.dest_dir = "repo";
}

namespace { //protobuf/build_defs/cpp_opts.bzl

void config_target(cxx::CxxContext &x) {
    if (x.cfg["cxx_toolchain"] == "msvc")
        x.cflags = {
            "/wd4065",  // switch statement contains 'default' but no 'case' labels
            "/wd4116",  // unnamed type definition in parentheses
            "/wd4146",  // unary minus operator applied to unsigned type
            "/wd4175",  // not all control paths return a value
            "/wd4244",  // 'conversion' conversion from 'type1' to 'type2', possible loss of data
            "/wd4251",  // 'identifier' : class 'type' needs to have dll-interface to be used by clients of class 'type2'
            "/wd4267",  // 'var' : conversion from 'size_t' to 'type', possible loss of data
            "/wd4305",  // 'identifier' : truncation from 'type1' to 'type2'
            "/wd4307",  // 'operator' : integral constant overflow
            "/wd4309",  // 'conversion' : truncation of constant value
            "/wd4334",  // 'operator' : result of 32-bit shift implicitly converted to 64 bits (was 64-bit shift intended?)
            "/wd4355",  // 'this' : used in base member initializer list
            "/wd4506",  // no definition for inline function 'function'
            "/wd4800",  // 'type' : forcing value to bool 'true' or 'false' (performance warning)
            "/wd4996",  // The compiler encountered a deprecated declaration.
            "/utf-8",   // Set source and execution character sets to UTF-8
            "/bigobj"   // Allow big object
        };
    
    if ((x.cfg["cxx_toolchain"]=="llvm" || x.cfg["cxx_toolchain"]=="gcc") && x.cfg["os"]=="linux") {
        if (x.cfg["optimization"] == "release")
            x.cflags = {
                "-Wno-sign-compare",
                "-Wno-nonnull",
                "-Wno-missing-field-initializers",
                "-Wno-overloaded-virtual",
                "-Wno-attributes",
                "-Wno-deprecated-declarations",
            };
        else
            x.cflags = {
                "-Woverloaded-virtual",
                "-Wno-sign-compare",
                "-Wno-nonnull",
                "-Wno-missing-field-initializers",
                "-Wno-deprecated-declarations"
            };
    }
    
    x.defines = {"HAVE_ZLIB", "GOOGLE_PROTOBUF_CMAKE_BUILD"};

    if (x.role == 'x') {
        if (x.cfg["cxx_toolchain"] == "msvc")
            x.ldflags = {
                "-ignore:4221",
                "Shell32.lib"
            };
        else if (x.cfg["os"] == "mac")
            x.ldflags = {
                "-lpthread",
                "-lm",
                "-framework", "CoreFoundation"
            };
        else
            x.ldflags = {
                "-lpthread",
                "-lm"
            };
    }
}

std::vector<std::string> add_prefix(std::vector<std::string> in, std::string prefix)
{
    for (auto &it : in)
        it = prefix + it;
    return in;
}

} //namespace<>

cxx_sources("protobuf_headers", x) {
    x.pub.include_dirs = {"repo/src"};
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

// dir : repo/third_party/utf8_range
// ---------------------------------

cxx_static("utf8_range", x) {
    x.pub.include_dirs = {"repo/third_party/utf8_range"};
    x.srcs = {"repo/third_party/utf8_range/utf8_range.c"};
}

alias("utf8_validity", x) {
    x.actual_label = ":utf8_range";
}

// repo/cmake/libupb.cmake
// dir : repo/upb
// --------------
cxx_static("upb", x) {
    x.pub.include_dirs = x.include_dirs = {"repo/upb/reflection/cmake", "repo"};
    x.srcs = add_prefix(libupb_srcs, "repo/")
           + add_prefix({
               "google/protobuf/descriptor.upb_minitable.c",
               "google/protobuf/json_enumvalue_options.upb_minitable.c"
           }, "repo/upb/reflection/cmake/");

    config_target(x);
    x.add_dep(":utf8_range", cxx::private_dep);
}

// repo/cmake/upb_generators.cmake
// -------------------------------

cxx_executable("protoc-gen-upb", x) {
    config_target(x);
    x.include_dirs = {"repo/src", "repo/upb_generator/cmake"};
    x.srcs = add_prefix(protoc_gen_upb_srcs, "repo/")
           + add_prefix({"google/protobuf/compiler/plugin.upb_minitable.c"}, "repo/upb_generator/cmake/");
    x.add_dep(":upb", cxx::private_dep);
    x.add_dep(":utf8_validity", cxx::private_dep);
    x.add_dep(":libprotobuf", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp", cxx::private_dep);
}

cxx_executable("protoc-gen-upbdefs", x) {
    config_target(x);
    x.include_dirs = {"repo/src", "repo/upb_generator/cmake"};
    x.srcs = add_prefix(protoc_gen_upbdefs_srcs, "repo/")
           + add_prefix({"google/protobuf/compiler/plugin.upb_minitable.c"}, "repo/upb_generator/cmake/");
    x.add_dep(":upb", cxx::private_dep);
    x.add_dep(":utf8_validity", cxx::private_dep);
    x.add_dep(":libprotobuf", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp", cxx::private_dep);
}


cxx_sources("libprotoc_sources", x) {
    x.include_dirs = {"repo/src", "repo"};
    x.pub.include_dirs = {"repo/src"};
    config_target(x);
    x.srcs = add_prefix(libprotoc_srcs, "repo/");
    x.add_dep(":upb", cxx::inherit);
    x.add_dep(":utf8_validity", cxx::inherit);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

cxx_sources("libprotoc_shared_sources", x) {
    x.include_dirs = {"repo/src", "repo"};
    x.pub.include_dirs = {"repo/src"};
    config_target(x);
    x.defines += {
        "PROTOBUF_USE_DLLS", "LIBPROTOC_EXPORTS", "ABSL_CONSUME_DLL"
    };
    x.srcs = add_prefix(libprotoc_srcs, "repo/");
    x.add_dep(":upb", cxx::inherit);
    x.add_dep(":utf8_validity", cxx::inherit);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

cxx_static("libprotoc", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "protoc.lib" : "libprotoc.a";
    x.add_dep(":libprotoc_sources", cxx::inherit | cxx::archive);
    x.add_dep(":libprotobuf", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_static", cxx::inherit);
}

cxx_shared("libprotoc_shared", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "protoc.dll" : "libprotoc.so";
    x.defines = {"PROTOBUF_USE_DLLS", "LIBPROTOC_EXPORTS"};
    x.pub.defines = {"PROTOBUF_USE_DLLS"};
    x.add_dep(":libprotoc_shared_sources", cxx::inherit);
    x.add_dep(":libprotobuf_shared", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_shared", cxx::private_dep);
}

cxx_executable("protoc", x) {
    x.include_dirs = {"repo/src", "repo"};
    x.srcs = {"repo/src/google/protobuf/compiler/main.cc"};
    config_target(x);
    x.add_dep(":libprotoc", cxx::private_dep);
    x.add_dep(":libprotobuf", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp", cxx::private_dep);
}


alias("host_compiler", x) {
    x.actual_label = ":protoc";
    x.load_named_config("host_release");
}

cxx_sources("libprotobuf-lite_sources", x) {
    x.include_dirs = {"repo/src", "repo"};
    x.pub.include_dirs = {"repo/src"};
    config_target(x);
    x.srcs = add_prefix(libprotobuf_lite_srcs, "repo/");
    x.add_dep(":utf8_validity", cxx::inherit);
    x.add_dep("@third_party//zlib", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

cxx_sources("libprotobuf-lite_shared_sources", x) {
    x.include_dirs = {"repo/src", "repo"};
    x.pub.include_dirs = {"repo/src"};
    config_target(x);
    x.defines += {
        "PROTOBUF_USE_DLLS", "LIBPROTOBUF_EXPORTS", "ABSL_CONSUME_DLL"
    };
    x.srcs = add_prefix(libprotobuf_lite_srcs, "repo/");
    x.add_dep(":utf8_validity", cxx::inherit);
    x.add_dep("@third_party//zlib", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

cxx_static("libprotobuf-lite", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "protobuf-lite.lib" : "libprotobuf-lite.a";
    x.add_dep(":libprotobuf-lite_sources", cxx::inherit | cxx::archive);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_static", cxx::inherit);
}

cxx_shared("libprotobuf-lite_shared", x) {
    x.perferred_binary_name = x.cfg["os"] == "win"
        ? "protobuf-lite.dll" : "libprotobuf-lite.so";
    x.defines = {"PROTOBUF_USE_DLLS", "LIBPROTOBUF_EXPORTS"};
    x.pub.defines = {"PROTOBUF_USE_DLLS"};
    x.add_dep(":libprotobuf-lite_shared_sources", cxx::inherit);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_shared", cxx::private_dep);
}

cxx_sources("libprotobuf_sources", x) {
    x.include_dirs = {"repo/src", "repo"};
    x.pub.include_dirs = {"repo/src"};
    if (x.cfg["cxx_toolchain"] == "gcc" || x.cfg["cxx_toolchain"] == "llvm")
        x.pub.cflags += {"-Wno-deprecated-declarations"};
    config_target(x);
    x.srcs = add_prefix(libprotobuf_srcs, "repo/");
    x.add_dep(":utf8_validity", cxx::inherit);
    x.add_dep("@third_party//zlib", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

cxx_sources("libprotobuf_shared_sources", x) {
    x.include_dirs = {"repo/src", "repo"};
    x.pub.include_dirs = {"repo/src"};
    if (x.cfg["cxx_toolchain"] == "gcc" || x.cfg["cxx_toolchain"] == "llvm")
        x.pub.cflags += {"-Wno-deprecated-declarations"};
    config_target(x);
    x.defines += {
        "PROTOBUF_USE_DLLS", "LIBPROTOBUF_EXPORTS", "ABSL_CONSUME_DLL"
    };
    x.srcs = add_prefix(libprotobuf_srcs, "repo/");
    x.add_dep(":utf8_validity", cxx::inherit);
    x.add_dep("@third_party//zlib", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

cxx_static("libprotobuf", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "protobuf.lib" : "libprotobuf.a";
    x.add_dep(":libprotobuf_sources", cxx::inherit | cxx::archive);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_static", cxx::inherit);
}

cxx_shared("libprotobuf_shared", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "protobuf.dll" : "libprotobuf.so";
    x.defines = {"PROTOBUF_USE_DLLS", "LIBPROTOBUF_EXPORTS"};
    x.pub.defines = {"PROTOBUF_USE_DLLS"};
    x.add_dep(":libprotobuf_shared_sources", cxx::inherit);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_shared", cxx::private_dep);
}

alias("protobuf-lite_static", x) { x.actual_label = ":libprotobuf-lite"; }
alias("protobuf_static", x)      { x.actual_label = ":libprotobuf"; }
alias("protoc_static", x)        { x.actual_label = ":libprotoc"; }

alias("protobuf", x) {
    x.actual_label = ":libprotobuf";
}
