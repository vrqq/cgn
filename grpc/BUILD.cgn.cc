#include "grpc_src.h"
#include "common.cgn.h"
#include "third_party.cgn.h"
#include "@third_party/protobuf/proto.cgn.h"
#include <cgn>

// 1.85.4
git("grpc.git", x) {
    x.repo = "https://github.com/grpc/grpc.git";
    x.commit_id = "ee6c934222c4ad96bbec18845c4d8e8762983189";
    x.dest_dir = repo_dir;
    x.post_script.cwd = "repo";
    x.post_script.command = {
        "git", "submodule", "update", "--init", "third_party/grpc-proto"
    };
}

// Sources from gRPC's gpr support library are needed by both core variants.
static const std::vector<std::string> grpc_support_sources = {
    "src/core/config/config_vars.cc",
    "src/core/config/config_vars_non_generated.cc",
    "src/core/config/load_config.cc",
    "src/core/lib/event_engine/thread_local.cc",
    "src/core/util/alloc.cc",
    "src/core/util/crash.cc",
    "src/core/util/examine_stack.cc",
    "src/core/util/fork.cc",
    "src/core/util/gpr_time.cc",
    "src/core/util/host_port.cc",
    "src/core/util/iphone/cpu.cc",
    "src/core/util/linux/cpu.cc",
    "src/core/util/linux/env.cc",
    "src/core/util/log.cc",
    "src/core/util/mpscq.cc",
    "src/core/util/msys/tmpfile.cc",
    "src/core/util/posix/cpu.cc",
    "src/core/util/posix/env.cc",
    "src/core/util/posix/stat.cc",
    "src/core/util/posix/string.cc",
    "src/core/util/posix/sync.cc",
    "src/core/util/posix/thd.cc",
    "src/core/util/posix/time.cc",
    "src/core/util/posix/tmpfile.cc",
    "src/core/util/strerror.cc",
    "src/core/util/string.cc",
    "src/core/util/sync.cc",
    "src/core/util/sync_abseil.cc",
    "src/core/util/tchar.cc",
    "src/core/util/time_precise.cc",
    "src/core/util/time_util.cc",
    "src/core/util/windows/cpu.cc",
    "src/core/util/windows/env.cc",
    "src/core/util/windows/stat.cc",
    "src/core/util/windows/string.cc",
    "src/core/util/windows/string_util.cc",
    "src/core/util/windows/sync.cc",
    "src/core/util/windows/thd.cc",
    "src/core/util/windows/time.cc",
    "src/core/util/windows/tmpfile.cc",
};

// Build RE2 as sources inside the final gRPC binary. The standalone RE2
// target exposes its private static Abseil objects, which cannot be mixed with
// the shared Abseil variant without duplicate symbols.
cxx_sources("grpc_re2_sources", x) {
    const std::string root = api.get_filepath("@third_party//re2/repo/");
    x.include_dirs = x.pub.include_dirs = {
        cgn::make_path_base_working(root)
    };
    for (const auto &source : std::vector<std::string>{
        "re2/bitmap256.cc", "re2/bitstate.cc", "re2/compile.cc",
        "re2/dfa.cc", "re2/filtered_re2.cc", "re2/mimics_pcre.cc",
        "re2/nfa.cc", "re2/onepass.cc", "re2/parse.cc",
        "re2/perl_groups.cc", "re2/prefilter.cc", "re2/prefilter_tree.cc",
        "re2/prog.cc", "re2/re2.cc", "re2/regexp.cc", "re2/set.cc",
        "re2/simplify.cc", "re2/tostring.cc", "re2/unicode_casefold.cc",
        "re2/unicode_groups.cc", "util/rune.cc", "util/strutil.cc"
    }) {
        x.srcs += {cgn::make_path_base_working(root + source)};
    }
    if (x.cfg["optimization"] == "release")
        x.defines = {"NDEBUG"};
    if (x.cfg["cxx_toolchain"] != "msvc")
        x.cflags = {"-pthread", "-Wall", "-Wextra",
                    "-Wno-unused-parameter", "-Wno-missing-field-initializers"};
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
}

// Common compile settings and external dependencies. Abseil and Protobuf are
// linked by the final static/shared wrappers so each variant stays consistent.
cxx_sources("grpc_build_settings", x) {
    if (x.cfg["os"] == "mac")
        x.pub.ldflags += {"-framework", "CoreFoundation"};
    if (x.cfg["cxx_toolchain"] != "msvc") {
        x.pub.cflags = {
            "-Wno-implicit-fallthrough",
            "-Wno-missing-field-initializers",
            "-Wno-unused-parameter"
        };
    }
    x.pub.include_dirs = {
        repo_dir + "/include",
        repo_dir,
        repo_dir + "/src/core/ext/upb-gen",
        repo_dir + "/src/core/ext/upbdefs-gen"
    };
    x.add_dep(":libgrpc_third_party_xxhash", cxx::inherit);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_headers", cxx::inherit);
    x.add_dep("@third_party//protobuf:protobuf_headers", cxx::inherit);
    x.add_dep(":grpc_re2_sources", cxx::inherit);
    x.add_dep("@third_party//c-ares", cxx::inherit);
    x.add_dep("@third_party//zlib", cxx::inherit);
}

cxx_sources("grpc_common_sources", x) {
    x.srcs = add_prefix(repo_dir + "/", GRPC_COMMON_SRCS + grpc_support_sources);
    x.add_dep(":grpc_build_settings", cxx::inherit);
    x.add_dep(":libgrpc_third_party_upb", cxx::inherit);
    x.add_dep(":libgrpc_third_party_utf8_range", cxx::inherit);
    x.add_dep(":libgrpc_third_party_libaddress_sorting", cxx::inherit);
}

cxx_sources("grpc_common_shared_sources", x) {
    if (x.cfg["cxx_toolchain"] != "msvc")
        x.cflags += {"-fvisibility=default"};
    x.defines = {
        "GPR_DLL_EXPORTS", "GRPC_DLL_EXPORTS", "GRPCXX_DLL_EXPORTS",
        "PROTOBUF_USE_DLLS", "ABSL_CONSUME_DLL"
    };
    x.srcs = add_prefix(repo_dir + "/", GRPC_COMMON_SRCS + grpc_support_sources);
    x.add_dep(":grpc_build_settings", cxx::inherit);
    x.add_dep(":libgrpc_third_party_upb", cxx::inherit);
    x.add_dep(":libgrpc_third_party_utf8_range", cxx::inherit);
    x.add_dep(":libgrpc_third_party_libaddress_sorting", cxx::inherit);
}

cxx_sources("grpc_secure_sources", x) {
    x.srcs = add_prefix(repo_dir + "/", GRPC_SECURE_SRCS);
    x.add_dep(":grpc_common_sources", cxx::inherit);
    x.add_dep("@third_party//boringssl:ssl", cxx::inherit);
}

cxx_sources("grpc_secure_shared_sources", x) {
    if (x.cfg["cxx_toolchain"] != "msvc")
        x.cflags += {"-fvisibility=default"};
    x.defines = {
        "GPR_DLL_EXPORTS", "GRPC_DLL_EXPORTS", "GRPCXX_DLL_EXPORTS",
        "PROTOBUF_USE_DLLS", "ABSL_CONSUME_DLL"
    };
    x.srcs = add_prefix(repo_dir + "/", GRPC_SECURE_SRCS);
    x.add_dep(":grpc_common_shared_sources", cxx::inherit);
    x.add_dep("@third_party//boringssl:ssl_shared", cxx::inherit);
}

cxx_sources("grpc_unsecure_sources", x) {
    x.srcs = add_prefix(repo_dir + "/", GRPC_UNSECURE_SRCS);
    x.add_dep(":grpc_common_sources", cxx::inherit);
}

cxx_sources("grpc_unsecure_shared_sources", x) {
    if (x.cfg["cxx_toolchain"] != "msvc")
        x.cflags += {"-fvisibility=default"};
    x.defines = {
        "GPR_DLL_EXPORTS", "GRPC_DLL_EXPORTS", "GRPCXX_DLL_EXPORTS",
        "PROTOBUF_USE_DLLS", "ABSL_CONSUME_DLL"
    };
    x.srcs = add_prefix(repo_dir + "/", GRPC_UNSECURE_SRCS);
    x.add_dep(":grpc_common_shared_sources", cxx::inherit);
}


cxx_static("libgrpc++", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "grpc++.lib" : "libgrpc++.a";
    x.add_dep(":grpc_secure_sources", cxx::inherit | cxx::archive);
    x.add_dep("@third_party//protobuf:libprotobuf", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_static", cxx::inherit);
}

cxx_shared("libgrpc++_shared", x) {
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "grpc++.dll" : "libgrpc++.so";
    x.defines = {"GPR_DLL_EXPORTS", "GRPC_DLL_EXPORTS", "GRPCXX_DLL_EXPORTS"};
    x.pub.defines = {"GPR_DLL_IMPORTS", "GRPC_DLL_IMPORTS", "GRPCXX_DLL_IMPORTS"};
    x.add_dep(":grpc_secure_shared_sources", cxx::inherit);
    x.add_dep("@third_party//protobuf:libprotobuf_shared", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_shared", cxx::private_dep);
}

cxx_static("libgrpc++_unsecure", x) {
    x.perferred_binary_name = x.cfg["os"] == "win"
        ? "grpc++_unsecure.lib" : "libgrpc++_unsecure.a";
    x.add_dep(":grpc_unsecure_sources", cxx::inherit | cxx::archive);
    x.add_dep("@third_party//protobuf:libprotobuf", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_static", cxx::inherit);
}

cxx_shared("libgrpc++_unsecure_shared", x) {
    x.perferred_binary_name = x.cfg["os"] == "win"
        ? "grpc++_unsecure.dll" : "libgrpc++_unsecure.so";
    x.defines = {"GPR_DLL_EXPORTS", "GRPC_DLL_EXPORTS", "GRPCXX_DLL_EXPORTS"};
    x.pub.defines = {"GPR_DLL_IMPORTS", "GRPC_DLL_IMPORTS", "GRPCXX_DLL_IMPORTS"};
    x.add_dep(":grpc_unsecure_shared_sources", cxx::inherit);
    x.add_dep("@third_party//protobuf:libprotobuf_shared", cxx::private_dep);
    x.add_dep("@third_party//abseil-cpp:abseil-cpp_shared", cxx::private_dep);
}

// protoc gRPC plugins
cxx_sources("libgrpc_plugin_support", x) {
    x.srcs = add_prefix(repo_dir + "/", {
        "src/compiler/cpp_generator.cc",
        "src/compiler/proto_parser_helper.cc",
        "src/compiler/python_generator.cc"
    });
    x.add_dep(":grpc_build_settings", cxx::inherit);
    x.add_dep("@third_party//protobuf:libprotoc", cxx::inherit);
}

cxx_executable("protoc-gen-grpc-cpp-plugin", x) {
    x.pub.include_dirs = {repo_dir + "/include"};
    x.srcs = add_prefix(repo_dir + "/", {"src/compiler/cpp_plugin.cc"});
    x.add_dep(":libgrpc_plugin_support", cxx::private_dep);
}

cxx_executable("protoc-gen-grpc-python-plugin", x) {
    x.srcs = add_prefix(repo_dir + "/", {"src/compiler/python_plugin.cc"});
    x.add_dep(":libgrpc_plugin_support", cxx::private_dep);
}

// gRPC C++ reflection
protobuf("reflection_proto", x) {
    const std::string proto_root = repo_dir + "/third_party/grpc-proto";
    x.include_dirs = {proto_root};
    x.lang = x.Cxx;
    x.srcs = add_prefix(proto_root + "/", {
        "grpc/reflection/v1/reflection.proto",
        "grpc/reflection/v1alpha/reflection.proto"
    });
    x.grpc_plugin_label = ":protoc-gen-grpc-cpp-plugin";
}

cxx_static("libgrpc++_reflection", x) {
    x.srcs = add_prefix(repo_dir + "/", {
        "src/cpp/ext/proto_server_reflection.cc",
        "src/cpp/ext/proto_server_reflection_plugin.cc"
    });
    x.add_dep(":reflection_proto", cxx::inherit | cxx::archive);
    x.add_dep(":libgrpc++", cxx::inherit);
}

// Generated upb descriptors used by the core implementation.
cxx_sources("libgrpc_upb_protos", x) {
    x.include_dirs = x.pub.include_dirs = add_prefix(repo_dir + "/", {
        "src/core/ext/upb-gen",
        "src/core/ext/upbdefs-gen"
    });
    x.srcs = add_prefix(repo_dir + "/", {
        "src/core/ext/upb-gen/**.c",
        "src/core/ext/upbdefs-gen/**.c"
    });
    x.add_dep(":libgrpc_third_party_upb_headers", cxx::inherit);
}

alias("grpc_static", x) { x.actual_label = ":libgrpc++"; }
alias("grpc_shared", x) { x.actual_label = ":libgrpc++_shared"; }

alias("grpc", x) {
    x.actual_label = ":libgrpc++";
}
