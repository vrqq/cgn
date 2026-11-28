#include <cgn>

git("gflags.git", x) {
    x.repo = "https://github.com/gflags/gflags.git";
    x.commit_id = "8f30ebfb2b206a8bd3a97ffe3b59009a952343e6";
}

cmake("gflags", x) {
    x.sources_dir = "repo";
    x.vars["REGISTER_INSTALL_PREFIX"] = "OFF";
    x.outputs = {
        x.cfg["optimization"] == "debug"
            ? "lib/libgflags_debug.a" : "lib/libgflags.a",
        "bin/gflags_completions.sh",
    };
}

// cxx_static("gflags", x) {
//     x.include_dirs =  x.pub.include_dirs = {"src/include"};
//     x.defines = {
//         "GFLAGS_BAZEL_BUILD", "GFLAGS_INTTYPES_FORMAT_C99", "GFLAGS_IS_A_DLL=0",
//         "HAVE_STDINT_H", "HAVE_SYS_TYPES_H", "HAVE_INTTYPES_H", "HAVE_SYS_STAT_H",
//         "HAVE_STRTOLL", "HAVE_STRTOQ", "HAVE_RWLOCK",
//     };
//     x.srcs = {"/src/src/gflags.cc", "/src/src/gflags_completions.cc", 
//               "/src/src/gflags_reporting.cc"};

//     if (x.cfg["os"] == "win") {
//         x.srcs += {"/src/src/windows_port.cc"};
//         x.defines += {"OS_WINDOWS"};
//     }else
//         x.defines += {"HAVE_UNISTD_H", "HAVE_FNMATCH_H", "HAVE_PTHREAD"};
// }
